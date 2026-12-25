---
name: project-overview
description: What Hero's Tail Recompiled is, and the owner's standing decisions with their reasons
metadata:
  type: project
---

A static recompilation of *Spyro: A Hero's Tail* from its original Xbox
release, built on the xboxrecomp toolkit. The state is in the repo:
`docs/roadmap.md`, `docs/coverage.md`, `docs/game-notes/`.

The owner's standing decisions:

- The Xbox version is the base because its x86 code and XDK libraries are
  what the toolkit translates.
- The European and the US disc both have to run. Neither is the main one.
- First the whole game as it was, improvements after that, switchable.
- Windows first, Linux built early, macOS after it, Android later.
- "Spyro" appears only in the subtitle, since the name is a trademark.

**How to apply:** product questions (names, defaults, what becomes a
setting) are the owner's: ask with a recommendation. Technical choices:
[[technical-decisions]].
