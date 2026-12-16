# unfreeze

Keeps your Linux desktop responsive while heavy work runs in the background.

Start a big C++ build and the desktop usually freezes: the mouse stutters,
windows stop drawing, and eventually something gets killed. unfreeze runs
heavy jobs inside a memory budget that leaves a reserve for your desktop, so
the jobs pay for their own memory pressure instead of your apps. When several
jobs can't fit at once, it pauses some and lets the others run at full speed,
then swaps them, instead of letting all of them crawl or get killed.

**Status:** early, but usable. No root needed.

## Use it

```sh
unfreeze                       # open the dashboard
unfreeze run make -j16         # run a heavy job under unfreeze
unfreeze status                # the budget and every job's state
unfreeze why                   # what it did recently, and why
unfreeze pause ninja           # pause a job until you resume it
unfreeze resume ninja
unfreeze stop ninja
```

The dashboard shows where your memory is going, what each job is doing and
why, and lets you start, pause, resume and stop jobs, start or stop the
daemon, and run the benchmark, all from the keyboard.

`unfreeze run` starts the background daemon if it isn't running. To cap what
jobs may ever use together, start it yourself:

```sh
unfreeze daemon --max-budget 8G
```

## How it works

- **A budget for jobs.** Every job runs in its own systemd unit inside
  `unfreeze-jobs.slice`. The slice gets a memory limit (`memory.high`) of what
  the jobs use plus what's free, minus a reserve for the desktop (10% of RAM,
  at least 1 GiB). A job that grows past it has to reclaim its own memory,
  so your browser and editor don't pay for it.
- **Spotting thrashing.** A job that needs more memory than it has keeps
  pulling pages back from swap. unfreeze watches each job's refault rate.
- **Taking turns.** If jobs thrash because they don't fit together, it pauses
  the one that has run longest (freezes it and moves its memory to swap) and
  lets the rest run at full speed. Paused jobs resume when there's room, and
  jobs that can't fit together take turns.
- **Never surprises you.** A job you pause stays paused. Every decision is
  logged with its reason (`unfreeze why`, and the dashboard).

## Measure your own desktop

`unfreeze bench` runs a small probe that behaves like your compositor,
redrawing every 16 ms, and records how late each frame is while a heavy job
runs. It fills memory on purpose, so **the desktop may freeze during the
test**; save your work first.

```sh
unfreeze bench                       # built-in memory hog
unfreeze bench -- ninja -C build     # or a real build
```

## Build

Needs Linux 5.19 or newer (cgroup v2, PSI, `memory.reclaim`), systemd, a
C++20 compiler, CMake and FTXUI (`ftxui-devel` on Fedora).

```sh
cmake -B build && cmake --build build
./build/src/unfreeze
```

## Documentation

- [Existing tools and how they compare](docs/landscape.md)
- [Contributing](CONTRIBUTING.md)
