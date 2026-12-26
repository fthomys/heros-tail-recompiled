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
- Never assume these two: many players have only one disc, and there may be
  versions nobody has added yet. The launcher shows what somebody has and
  nothing else.
- First the whole game as it was, improvements after that, switchable.
- Windows first, Linux built early, macOS after it, Android later.
- "Spyro" appears only in the subtitle, since the name is a trademark.
- A key stands for what a figure can do and answers when the game asks for
  that; it is no button of a controller. A click does what it points at and
  never stands in for Enter.
- The game's L and R are on LB and RB of today's controllers, not on the
  triggers.
- Saved games of our own and importing come after the game is playable. A
  chosen file is only read.
- Sound: Dolby Digital 5.1 is the goal. Pro Logic II was never in this version.
- The CI builds and checks. No packages, nightlies or releases until the owner
  asks for them.

**How to apply:** product questions (names, defaults, what becomes a
setting) are the owner's: ask with a recommendation. Technical choices:
[[technical-decisions]].
