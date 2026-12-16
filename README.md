# unfreeze

Keeps your Linux desktop responsive while heavy work runs in the background.

Start a big C++ build and the desktop usually freezes: the mouse stutters,
windows stop drawing, and eventually something gets killed. unfreeze protects
the compositor and the app you're using, slows background jobs down when
there isn't enough memory for everyone, and pauses them instead of killing
them when things get really tight.

**Status:** design stage. Nothing to install yet.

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
