# Codex Naturalis

A C++17 reimplementation of the board game *Codex Naturalis*, written for the LO02 course
project (A26). Play solo against Tybor, share a keyboard in a two- to four-player game,
or host a two- to four-player LAN room. A native Windows window provides mouse controls
for the menu, room setup and match. The host can replay a game from its seed, seats
and accepted actions.

## Quick start

```
cd codex
build.bat                 builds the desktop application and terminal engine
bin\codex-desktop.exe     graphical menu and game window
bin\codex.exe             terminal menu and command-line tools
bin\codex.exe solo        straight into a solo game
bin\codex.exe multi       straight into a two-player hot-seat game
bin\codex.exe host 2 Alice
bin\codex.exe join 127.0.0.1 Bob
bin\codex.exe dump        a bot plays a whole game and writes replay.txt
bin\codex.exe replay      rebuilds that game from the log
bin\codex.exe frame       prints one frame, for screenshots
bin\codex.exe frame menu  prints the menu, for screenshots
```

Windows with the MSVC command line tools is enough. Networking uses the operating system's
sockets library. See the [build and controls guide](codex/README.md).

## What is where

| Path | Contents |
|---|---|
| `codex/skeleton/include`, `codex/skeleton/src` | the sources, one file per layer |
| `codex/docs` | class design, rules specification, card data, roadmap |
| `codex/tools/gen_data.py` | generates `data.hpp` from `codex/assets/data.json` |
| `codex/README.md` | layout, controls and determinism, in detail |

The code is layered one way only — `types` ← `model` ← `control` ← `view` — so the rules
never depend on the terminal front end.

## Design and demo

- [Code design report](codex/docs/CODE_DESIGN.md)
- [Editable UML class diagram](codex/docs/CODE_DESIGN_UML.drawio) · [SVG preview](codex/docs/CODE_DESIGN_UML.svg)
- [Video script and recording directions](codex/docs/VIDEO_SCRIPT.md)
- [LAN setup and protocol](codex/docs/multi.md)
