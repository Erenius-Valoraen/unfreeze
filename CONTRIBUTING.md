# Contributing

Thanks for looking. A few rules keep this codebase easy to read for the next
person.

## Code

- **Short files.** One file, one idea. If a file passes about 300 lines, it
  probably wants to be split.
- **Short functions.** If you need a comment to explain where one part of a
  function ends, that part wants to be its own function.
- **Plain names.** `pressure::read_cgroup` beats `PsiReaderManagerImpl`.
  Avoid abbreviations except the standard ones (PSI, PID, cgroup).
- **Comments explain why, not what.** The code says what it does. A comment is
  for the kernel quirk, the race, the reason for the odd number.
- **No dead code, no speculative abstractions.** Add the interface when the
  second implementation shows up.
- **Errors say what to do.** "cannot read /proc/pressure/memory: kernel built
  without CONFIG_PSI" is better than "io error".
- **Modern C++, kept simple.** C++20. RAII for every file descriptor and
  D-Bus object, no raw `new`/`delete`, no exceptions crossing the event loop.
  Templates only when they make the calling code clearer.
- **The root helper stays tiny.** It's the only code running as root, so
  every line there gets extra scrutiny. Logic belongs in the daemon.
- Run `clang-format` and `clang-tidy` before sending a change, and make sure
  the build passes with `-Wall -Wextra -Werror`.

## Building

```sh
cmake -B build
cmake --build build
ctest --test-dir build
```

Needs a C++20 compiler, CMake and FTXUI (`ftxui-devel` on Fedora). Tests use
GoogleTest if it's installed.

## Layout

```
src/
  bench/    the benchmark: probe, memory hog, statistics, report
  cli/      the unfreeze command and its subcommands
  common/   small helpers shared by everything (cgroups, PSI, /proc, processes)
  control/  the daemon's brain: budget, policy, tracker, actions, event log
  tui/      the dashboard (FTXUI)
tests/      unit tests (GoogleTest)
docs/       background and research
```

## Commits

- One logical change per commit.
- Subject line in the imperative, under about 60 characters:
  "Add per-cgroup PSI reader", not "added stuff".
- The body says why the change is needed, if it isn't obvious.

## Behaviour changes

If a change alters behaviour described in the README or the docs, update them
in the same pull request.
