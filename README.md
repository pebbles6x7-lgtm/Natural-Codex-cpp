# Codex Naturalis

A C++17 reimplementation of the board game *Codex Naturalis*, written for the LO02
course project (A26). It plays solo against the Tybor automa, in local pass-and-play
for two to four players, or over a LAN. There is a terminal front end and a Windows
desktop front end, and every match is reproducible from a seed and an action log.

## Quick start

```
cd codex
build.bat                    builds bin\codex.exe and bin\codex-desktop.exe
bin\codex.exe                terminal menu: solo, 2-4 seats, LAN host or join
bin\codex.exe solo           straight into a solo game
bin\codex.exe multi 2        straight into a two-player hot-seat game
bin\codex.exe dump           a bot plays a game and writes replay.txt
bin\codex.exe replay         rebuilds that game from the log
bin\codex.exe frame          prints one frame, for screenshots
bin\codex-desktop.exe        Windows GUI: solo, pass-and-play, LAN host/join
```

Windows with the MSVC command line tools is enough; there is no external dependency.
The terminal target builds with any C++17 compiler, while the desktop target uses
Win32, GDI+ and the Windows system libraries.

## What is where

| Path | Contents |
|---|---|
| `codex/skeleton/include`, `codex/skeleton/src` | engine, control, terminal view, replay and LAN |
| `codex/desktop` | Windows GUI, engine process adapter and vector card art |
| `codex/docs` | concise design, code and rules references |
| `codex/skeleton/include/data.hpp` | checked-in card and objective table generated from `codex/assets/data.json` |
| `codex/README.md` | build, controls, LAN and determinism in detail |
| `报告/` | delivered design report |

The code is layered one way only — `types` ← `model` ← `control` ← `view` — so the
rules never depend on the terminal front end. The desktop front end shares the same
engine.

## Status

Playable end to end: placement, coverage, objectives, the solo automa with three
difficulty levels, secret objective choice, the three spirit cards with endgame
colour declaration, symbol counters, the terminal and desktop front ends, LAN
multiplayer, replay and the end-of-game screen. The rule set follows
`codex/docs/RULES_SPEC.md`; the architecture is summarised in `codex/docs/DESIGN.md`.

## Hand-in

The delivery is built from tracked project code under `codex/`; local report drafts,
course material, snapshots and helper scripts are excluded from the repository.
