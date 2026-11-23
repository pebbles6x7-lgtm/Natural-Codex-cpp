# Codex Naturalis

A C++ reimplementation of the board game *Codex Naturalis*, written for LO02 A26.
Single player against the Tybor automa, or hot-seat for several players, in a terminal.

## Build

Needs a C++17 compiler. On Windows the build script finds the MSVC command line tools
itself and produces one self-contained executable, no DLLs and no build system:

```
build.bat
```

Output: `bin\codex.exe`. Any other toolchain can compile `skeleton\src\*.cpp` with
`-I skeleton\include`; nothing outside the standard library is used.

## Run

```
bin\codex.exe            solo game against Tybor
bin\codex.exe multi      hot-seat game for two to four players
bin\codex.exe dump       a bot plays a whole game and writes replay.txt
bin\codex.exe replay     rebuilds the game from replay.txt and prints the result
```

| Key | Action |
|---|---|
| arrows | move the cursor, or choose a slot to place on |
| 1 2 3 | pick a card from the hand |
| r | flip the chosen card |
| space | confirm, then draw |
| Q | quit |

The draw phase offers six sources: the four face up cards in the centre, then the
resource deck, then the gold deck.

## Layout

| Path | Contents |
|---|---|
| `skeleton/include` | headers, one per layer: `types`, `model`, `control`, `view`, plus `data` and `record` |
| `skeleton/src` | the matching implementations |
| `docs/CLASS_DESIGN.md` | every class, its responsibility and its contract |
| `docs/RULES_SPEC.md` | the rules as implemented, including the automa |
| `docs/CARD_DATA.md` | the 102 cards and 16 objectives |
| `docs/ROADMAP.md` | what is done, what is left, and why |
| `assets/data.json` | card data, input of the generator |
| `tools/gen_data.py` | writes `skeleton/include/data.hpp` from the data file |

Dependencies run one way only: `types` ← `model` ← `control` ← `view`, with `data` used
by `main` alone. The model never includes a view header, so a different front end can be
written against the same rules.

## Determinism

A game is fully described by its seed and the list of actions taken. `dump` records both
in `replay.txt`, and `replay` reproduces the same state from them, which is what makes the
game testable without a screen.
