# unfreeze

Keeps your Linux desktop responsive while heavy work runs in the background.

Start a big C++ build and the desktop usually freezes: the mouse stutters,
windows stop drawing, and eventually something gets killed. unfreeze protects
the compositor and the app you're using, slows background jobs down when
there isn't enough memory for everyone, and pauses them instead of killing
them when things get really tight.

**Status:** early. The benchmark works; the daemon is next.

## Measure your own desktop

`unfreeze bench` runs a small probe that behaves like your compositor,
redrawing every 16 ms, and records how late each frame is while a heavy job
runs. It reports stutters, freezes and how long the kernel spent stalled.

```sh
cmake -B build && cmake --build build
./build/src/unfreeze bench
```

By default the job is a built-in memory hog sized to push your machine into
memory pressure, so **the desktop may freeze during the test**. Save your work
first. `--pattern` picks how the hog grows: `burst` (all at once), `ramp`
(steadily, the default), `plateau` (hovers just under the limit) or `leak`
(grows and never touches old memory). To measure a real build instead:

```sh
./build/src/unfreeze bench -- ninja -C ~/src/llvm/build
```

Needs Linux 5.2 or newer with PSI enabled, systemd, a C++20 compiler and CMake.

## How it's different

- **Pause, don't kill.** A paused build can be resumed. A killed one can't.
- **Acts on what you feel.** It watches whether your desktop is actually
  stalling, not how much memory is free.
- **Background jobs run at full speed** when nothing else needs the machine.
- **Adaptive `-j`.** Builds started with `unfreeze run` use fewer jobs under
  memory pressure and go back to full speed afterwards.
- **Explains itself.** `unfreeze why` tells you what it did and why.

## Documentation

- [Existing tools and how they compare](docs/landscape.md)
- [Contributing](CONTRIBUTING.md)
