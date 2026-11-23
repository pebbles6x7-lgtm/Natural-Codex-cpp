# Codex Naturalis

A C++17 reimplementation of the board game *Codex Naturalis*, written for the LO02 course
project (A26). It plays in a terminal: solo against the Tybor automa, or hot-seat with two
to four players. A game is fully reproducible from a seed and an action log.

## Quick start

```
cd codex
build.bat                 compiles everything into bin\codex.exe
bin\codex.exe             solo game against the automa
bin\codex.exe multi       hot-seat game
bin\codex.exe dump        a bot plays a whole game and writes replay.txt
bin\codex.exe replay      rebuilds that game from the log
```

Windows with the MSVC command line tools is enough; there is no build system and no
external dependency. Any other C++17 compiler works with `-I codex/skeleton/include` over
`codex/skeleton/src/*.cpp`.

## What is where

| Path | Contents |
|---|---|
| `codex/skeleton/include`, `codex/skeleton/src` | the sources, one file per layer |
| `codex/docs` | class design, rules specification, card data, roadmap |
| `codex/tools/gen_data.py` | generates `data.hpp` from `codex/assets/data.json` |
| `codex/README.md` | layout, controls and determinism, in detail |

The code is layered one way only — `types` ← `model` ← `control` ← `view` — so the rules
never depend on the terminal front end.

## Status

Playable end to end: placement, coverage, objectives, the solo automa, secret objective
choice, scoring and the end-of-game screen. Not done yet: a hot-seat screen for the later
players, a GUI, and solo difficulty levels. `codex/docs/ROADMAP.md` has the reasoning.
