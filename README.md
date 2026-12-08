# Codex Naturalis

A C++17 reimplementation of the board game *Codex Naturalis*, written for the LO02 course
project (A26). It plays in a terminal: solo against the Tybor automa, or hot-seat with two
to four players. A game is fully reproducible from a seed and an action log.

## Quick start

```
cd codex
build.bat                 compiles everything into bin\codex.exe
bin\codex.exe             start menu: 1 solo, 2-4 hot-seat
bin\codex.exe solo        straight into a solo game
bin\codex.exe multi       straight into a two-player hot-seat game
bin\codex.exe dump        a bot plays a whole game and writes replay.txt
bin\codex.exe replay      rebuilds that game from the log
bin\codex.exe frame       prints one frame, for screenshots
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

## Modes

```
codex.exe            start menu: solo, 2-4 pass and play, LAN host, LAN join
codex.exe solo       straight into a solo game against Tybor
codex.exe multi N    pass and play with N seats
codex.exe host N IP  host a LAN room
codex.exe join IP    join a LAN room
codex.exe dump       play one game with a fixed policy and write replay.txt
codex.exe replay     rebuild the game from replay.txt
codex.exe frame      render one frame to stdout, for screenshots and layout checks
```

## Hand-in

`python codex/tools/package.py --verify` builds `dist/Projet.zip` from what git tracks,
adds `dist/RAPPORT.pdf` and `dist/DEMO.mp4` when they exist, and unpacks the archive in a
scratch directory to check that it still compiles.
