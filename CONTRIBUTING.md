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
- **No dead code, no speculative abstractions.** Add the trait when the second
  implementation shows up.
- **Errors say what to do.** "cannot read /proc/pressure/memory: kernel built
  without CONFIG_PSI" is better than "io error".
- Run `cargo fmt` and `cargo clippy` before sending a change.

## Layout

```
crates/
  unfreezed/        the user daemon
  unfreeze-helper/  the root helper
  unfreeze/         the CLI
  common/           shared types and the D-Bus interface
docs/              background and research
```

## Commits

- One logical change per commit.
- Subject line in the imperative, under about 60 characters:
  "Add per-cgroup PSI reader", not "added stuff".
- The body says why the change is needed, if it isn't obvious.

## Behaviour changes

If a change alters behaviour described in the README or the docs, update them
in the same pull request.
