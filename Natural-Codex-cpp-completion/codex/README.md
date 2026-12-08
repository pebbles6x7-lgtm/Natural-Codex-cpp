# Codex Naturalis

A C++ reimplementation of the board game *Codex Naturalis*, written for LO02 A26.
Play against Tybor, share one keyboard, or connect two to four players over a LAN.

## Build

Needs a C++17 compiler. On Windows the build script finds the MSVC command line tools
and builds the desktop window and the game engine.

```
build.bat
```

On Windows, launch `bin\codex-desktop.exe` and keep `bin\codex.exe` beside it.
The terminal engine can also run directly. The Windows network code uses WinSock. A non-MSVC compiler
on Windows must link `ws2_32`. For a POSIX C++17 toolchain, run
`c++ -std=c++17 -I skeleton/include skeleton/src/*.cpp -o codex`.

## Run

```
bin\codex-desktop.exe    graphical menu and game window
bin\codex.exe            terminal menu, including 2-4 seat games
bin\codex.exe solo       solo game against Tybor
bin\codex.exe multi      two-player pass-and-play
bin\codex.exe host 2 Alice
bin\codex.exe join 127.0.0.1 Bob
bin\codex.exe dump       a bot plays a whole game and writes replay.txt
bin\codex.exe replay     rebuilds the game from replay.txt and prints the result
```

| Key | Action |
|---|---|
| arrows | move the cursor, or choose a slot to place on |
| 1 2 3 | pick a card from the hand during card selection |
| 1–6 | choose a market card or deck during the draw phase |
| r | flip the chosen card |
| space | confirm the current placement or draw |
| h / w | toggle a hint / cancel placement |
| Q | quit |

The draw phase offers six sources: the four face up cards in the centre, then the
resource deck, then the gold deck.

## LAN

Click **Host a LAN room** on the host and **Join a LAN room** on each guest.
The terminal equivalents are **H** and **J**. The host also plays. Guests enter
the host's IPv4 address and the same TCP port, `40426` by default. Use `127.0.0.1`
for two terminals on one computer. Use the host's LAN IPv4 address on separate computers.
The terminal mode needs at least 100 columns by 30 rows. See the [LAN guide](docs/multi.md).

## Layout

| Path | Contents |
|---|---|
| `skeleton/include` | headers, one per layer: `types`, `model`, `control`, `view`, plus `data` and `record` |
| `skeleton/src` | the matching implementations |
| `desktop` | Win32 window, mouse controls, and integration with the game engine |
| `docs/CLASS_DESIGN.md` | every class, its responsibility and its contract |
| `docs/CODE_DESIGN.md` | implementation report for the current architecture |
| `docs/CODE_DESIGN_UML.svg` | application and domain class relationships |
| `docs/VIDEO_SCRIPT.md` | demo storyboard and voice-over |
| `docs/RULES_SPEC.md` | the rules as implemented, including the automa |
| `docs/CARD_DATA.md` | the 102 cards and 16 objectives |
| `docs/ROADMAP.md` | what is done, what is left, and why |
| `assets/data.json` | card data, input of the generator |
| `tools/gen_data.py` | writes `skeleton/include/data.hpp` from the data file |

Dependencies run one way only: `types` ← `model` ← `control` ← `view`, with `data` used
by `main` alone. The model never includes a view header, so a different front end can be
written against the same rules.

## Determinism

A replay stores the seed and accepted actions. Multiplayer saves the ordered seat
names as well. `dump` makes a solo replay for a quick check. Local matches and LAN hosts
write `replay.txt`. The `replay` command rebuilds the match from that file.

## Artwork

The Windows main menu uses Anna Maria Hussey's *Illustrations of British Mycology*,
Plate I (1847), from a public-domain scan. [Image source and credit](https://commons.wikimedia.org/wiki/File:Illustrations_of_British_mycology_(Plate_I)_(8619405980)-cropped.jpg)
