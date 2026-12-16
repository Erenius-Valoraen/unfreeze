# Landscape: Linux desktop anti-freeze tools (December 2026)

The question: when a heavy job (a C++ build, an LLM, a browser with 300 tabs) eats all RAM and CPU,
why does the Linux desktop freeze, what already exists to stop that, and where is the room for a
better, popular open source tool?

## Why the desktop freezes

1. **Thrashing, not OOM.** Long before memory is "full", the kernel starts evicting file-backed
   pages: the code of KWin, Plasma, Mesa, your terminal. Every frame now page-faults on disk or
   zram. The system is technically alive but frozen for minutes. The kernel OOM killer does not fire,
   because memory can still be reclaimed — just very slowly.
2. **Nobody tells the kernel what matters.** The compositor, the shell and the compiler all compete
   on equal terms. cgroup v2 can express "protect this, squeeze that" (`memory.min/low/high`,
   `cpu.weight`, `io.weight`), but desktops barely use it.
3. **Build tools don't know about memory.** `make -j20` / ninja start N jobs based on CPU count. A
   C++ TU or a link step can take 2-8 GB. The jobserver protocol limits CPU parallelism, not RAM.
4. **Bad defaults.** For example on this dev machine: zram swap with `swappiness=10` (biases the
   kernel toward evicting desktop code instead of compressing compiler heap) and MGLRU's
   `min_ttl_ms=0` (the kernel's built-in thrashing guard is off).

## Existing tools

### Userspace OOM killers (react by killing)

| Tool | Approach | Strengths | Weaknesses |
|---|---|---|---|
| **earlyoom** | Polls free RAM + swap %, kills highest `oom_score` | Simple, mature, widely packaged | Ignores PSI, so misses thrashing while swap isn't full; kills the job, losing work; process-group kill can take down the shell on some DEs |
| **nohang** (hakavlad) | earlyoom with PSI, rules, notifications, desktop config | Very capable | Huge config, lots of jargon; still a killer; small maintenance team |
| **systemd-oomd** | PSI per cgroup, kills whole cgroups | Integrated, default on Fedora | Slow defaults (80% pressure for 20s, desktop is long frozen); kills entire units; has killed `plasmashell` (KDE bug 403563); Ubuntu 26.10 *disabled* its session-level kill for this reason |
| **Kernel OOM killer** | Last resort when reclaim fails | Always there | Fires minutes too late, or never, while thrashing |
| **mem-guard** (new) | Polls every 2s, warns then stops biggest dev process / Docker container, GNOME indicator | Dev-workload aware, "stop" not kill | Polling, GNOME-only, small project |
| **ram-sentinel** (Rust crate) | Low-memory killer | — | Same family as earlyoom |

### Protection / prevention (keep the desktop alive)

| Tool | Approach | Notes |
|---|---|---|
| **uresourced** (Red Hat, Fedora) | Gives active user `MemoryMin=250M`, `CPUWeight/IOWeight=500` | Exists on this machine (that's where `user@1000.service MemoryMin=250M` comes from). 250 MB is too small to save a modern Plasma session; protects the whole user, not the compositor vs. the build |
| **prelockd** (hakavlad) | `mlock`s executables and shared libs of the desktop (~500 MB) | Directly attacks thrashing cause #1, effective in the author's tests; blunt, rarely packaged |
| **memavaild** (hakavlad) | Pushes selected cgroups into swap to keep memory available | Interesting idea, obscure |
| **MGLRU `min_ttl_ms`** (kernel) | Never evict working set younger than N ms; OOM-kill if impossible | Upstream says N=1000 "usually eliminates intolerable lags"; off by default |
| **le9 patch** | Protect clean file pages | Rejected upstream, lives in custom kernels |
| **Ubuntu 26.10 changes** | Lower OOM score for critical desktop services, disable oomd session kill | Distro policy, kernel OOM only; not portable |

### Priority daemons (CPU only)

| Tool | Approach | Notes |
|---|---|---|
| **system76-scheduler** | Boosts foreground window's process tree (nice), KWin script / GNOME extension integration, D-Bus | Good idea (foreground awareness), CPU-only; doesn't help memory thrashing, which is the real freeze |
| **ananicy-cpp** | Static rules database that renices known processes | Rules rot; CPU/IO nice only |
| **sched_ext** (`scx_lavd`, `scx_bpfland`) | BPF CPU schedulers for latency | Real CPU interactivity gains; nothing for memory |

### Build-side throttling

| Tool | Approach | Notes |
|---|---|---|
| **make-pace** (v0.1.0) | FIFO jobserver sized from CPU/memory and cgroup limits; coordinates cargo, make 4.4+, ninja 1.13+ | Closest to our "adaptive jobserver" idea. Very early. Wrapper-only, not part of a desktop system |
| **damper** | macOS: machine-wide cargo jobserver pool sized from memory pressure | Cargo-only, macOS-only, proves the idea |
| **ninja issue #1706** | Proposed `--psi-mem` / `--psi-io` in ninja itself | Never merged |
| Per-project hacks | FlashInfer, colcon-mem, CMake job pools sized by RAM | Shows how common the pain is |

### Observability

- **psi-notify** (Chris Down): desktop notification when PSI crosses a threshold. Unprivileged,
  tiny, tells you *that* it's bad, doesn't act.
- **low-memory-monitor** (GNOME/freedesktop): D-Bus signal so apps can shed caches. Unmaintained.

### Elsewhere (ideas to borrow)

- **Android:** `lmkd` driven by PSI triggers (no polling) + the **cached apps freezer** (cgroup v2
  freeze instead of kill; apps frozen 10s after going to the background, thawed instantly when
  needed). The most battle-tested pressure handling on Linux runs on phones, not desktops.
- **macOS:** memory compression + app freezing + jetsam priorities by app state.

## What nobody does (our opening)

1. **Pause instead of kill, as the default response.** Every desktop tool above kills. Android
   proved freezing works at billions-of-devices scale. A paused 40-minute build that resumes is
   worth far more than a killed one. Only small new projects try this.
2. **Adaptive parallelism wired into the system daemon.** make-pace and damper do it as standalone
   wrappers. Nobody combines it with system-wide pressure detection, so the daemon can shrink `-j`
   *because the desktop is suffering*, not because of a static memory budget.
3. **Protection sized to reality.** uresourced reserves 250 MB for an entire user. Nobody measures
   the compositor + shell + focused app working set and protects *that* with `memory.min`, while
   pushing heavy jobs down with `memory.high`.
4. **One coherent tool.** Today a well-tuned desktop needs earlyoom/oomd + prelockd + an MGLRU sysctl
   + system76-scheduler + make-pace + psi-notify, each with its own config. Nobody packages
   "protect, throttle, pause, kill" as one ladder.
5. **KDE.** Almost every new tool is GNOME-first (mem-guard, Nexora, system76-scheduler's best
   integration). Plasma has no good story, and its users are exactly the power users who compile
   things.
6. **Proof.** In this research I found **no reproducible benchmark** of any of these tools. Every
   comparison is forum anecdotes. A tool that ships a benchmark ("frame times and input latency
   during a Chromium build, before/after") wins arguments and gets adopted by distros.

## What a popular project needs (beyond being good)

- **Zero config that works out of the box.** earlyoom won Fedora over nohang on simplicity.
  Sensible defaults, a config file for the 5% who want it.
- **A 20-second demo.** GIF: build starts, desktop stays smooth, notification "Build throttled",
  click Resume. That's the README.
- **Numbers.** The benchmark above, published, reproducible (`unfreeze bench`).
- **Safe by default.** Never kill the compositor, never kill without having tried pause. Dry-run
  mode. Clear logs of every action ("why did it do that?").
- **Distro-friendly packaging.** Fedora COPR, AUR, Debian package, Flatpak-free (it's a system
  tool). Systemd units, D-Bus API documented, coexists with systemd-oomd instead of fighting it.
- **Desktop-neutral core.** KDE first (our gap), GNOME second, CLI for everything.
- **Upstreamable pieces.** Proposing the "protect the compositor" slice settings to KDE/GNOME,
  or the PSI jobserver to ninja, is how a project becomes the reference.

## Sources

- [Fedora: enable systemd-oomd by default](https://fedoraproject.org/wiki/Changes/EnableSystemdOomd)
- [Fedora devel: earlyoom vs alternatives discussion](https://lists.fedoraproject.org/archives/list/devel@lists.fedoraproject.org/message/MAOZU6TKRD2WBD4IX3PQEWOZCQLDR4VW/)
- [earlyoom man page](https://man.archlinux.org/man/earlyoom.1)
- [openSUSE: best OOM manager thread](https://forums.opensuse.org/t/best-oom-manager-for-tw/170619)
- [nohang](https://github.com/hakavlad/nohang), [prelockd](https://www.github.com/hakavlad/prelockd)
- [mem-guard](https://github.com/mostafaebrahimi/mem-guard), [Nexora](https://github.com/Kumarsujay03/nexora), [ram-sentinel](https://docs.rs/ram-sentinel)
- [KDE bug 403563: systemd-oomd kills plasmashell](https://bugs.kde.org/show_bug.cgi?id=403563)
- [Arch forums: Plasma freezes then OOM](https://bbs.archlinux.org/viewtopic.php?id=303051)
- [kde-memory-guardian](https://github.com/swipswaps/kde-memory-guardian/releases)
- [Ubuntu 26.10 memory pressure changes (Phoronix)](https://www.phoronix.com/news/Ubuntu-26.10-OOM-Adjustments), [OMG! Ubuntu](https://www.omgubuntu.co.uk/2026/09/ubuntu-memory-oomd-changes), [Launchpad #2139289](https://bugs.launchpad.net/bugs/2139289)
- [MGLRU thrashing prevention patch (min_ttl_ms)](https://lore.kernel.org/lkml/20220309021230.721028-12-yuzhao@google.com/), [2026 LKML MGLRU reclaim thread](https://lkml.iu.edu/2603.3/03169.html)
- [uresourced / reserve resources for active user (Fedora)](https://www.fedoraproject.org/wiki/Changes/Reserve_resources_for_active_user_WS), [LPC 2020 resource management slides](https://lpc.events/event/7/contributions/649/attachments/546/965/2020-lpc-resource-management.pdf)
- [system76-scheduler](https://www.github.com/pop-os/system76-scheduler)
- [CachyOS sched-ext guide](https://wiki.cachyos.org/el/configuration/sched-ext/), [scx_lavd LPC 2024](https://lpc.events/event/18/contributions/1713/attachments/1425/3058/scx_lavd-lpc-mc-24.pdf)
- [make-pace](https://github.com/fanyang89/make-pace), [damper](https://github.com/pecheriere/damper), [ninja #1706](https://github.com/ninja-build/ninja/issues/1706), [LLVM jobserver RFC](https://discourse.llvm.org/t/rfc-adding-gnu-make-jobserver-support-to-llvm-for-coordinated-parallelism/87034), [FlashInfer #3636](https://github.com/flashinfer-ai/flashinfer/pull/3636), [colcon-mem](https://github.com/benaliabderrahmane/colcon-mem/pull/1)
- [psi-notify](https://chrisdown.name/2020/05/06/psi-notify-notifying-before-cpu-memory-io-becomes-oversaturated.html)
- [low-memory-monitor mirror](https://github.com/codacy-open-source-projects-scans/low-memory-monitor)
- [Android cached apps freezer](https://source.android.com/docs/core/perf/cached-apps-freezer), [kswapd and lmkd](https://developer.android.com/topic/performance/memory/guide/kswapd-lmkd-interaction)
