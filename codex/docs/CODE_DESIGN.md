# Codex Naturalis — Code Design

C++17 · LO02 project · implementation reference

Two front ends share one rules engine and one data pipeline:

- `bin\codex.exe` — terminal game: solo, local pass-and-play, LAN host/join,
  `text`, `dump`, `replay`, `frame`, `glyphs`;
- `bin\codex-desktop.exe` — Windows GUI (Win32/GDI+): solo, pass-and-play, LAN
  host/join. It starts `codex.exe`, parses the terminal screen and sends keys back;
  rules and replay stay in the engine.

## Units

| Unit | Responsibility |
|---|---|
| `types` | Coordinates, symbols, enums and small shared values. |
| `CardLibrary`, `GameBuilder` | Card/objective tables and seeded solo or multiplayer setup. |
| `Game`, `Player`, `Board`, `Deck`, `SoloOpponent` | Rules and state. `Board` owns placements, covered corners, symbol counts and legal frontier. |
| `Session` | Keyboard state machine: Observe, Place, Draw. It stores no game. |
| `Terminal`, `Canvas`, `Layout`, `render*` | Terminal I/O, character buffer, diff output and screens. |
| `desktop/*` | Win32 GUI, engine process adapter, screen parser and vector card art. |
| `Recorder`, `applyActions` | Text action log and replay. |
| `LanRoom`, `joinLan` | TCP transport of screens and keys; the host owns the game. |
| `recommend` | Stateless strategy layer (`Advisor`, `GreedyAdvisor`). |

Dependency direction: `types ← model ← control ← view`; `data` is only included by
`library.cpp`. `data.hpp` is the checked-in table generated from `assets/data.json`.
`model` never includes a view, advisor or network header.

## Data and model

The catalogue has 105 cards (43 resource, 40 gold, 6 starters) and 16 objectives.
Three of the resource cards (ids 103–105) are spirit cards: `ResourceCard` objects
whose `kingdom` is `std::nullopt`, with 0 points, no cost and no permanent symbol.
`isSpiritCard` is the single predicate. Their two faces each have two hidden and two
empty corners. `skeleton/include/data.hpp` is the checked-in generated table.

`Board` keeps placed cards, corner coverage, visible-symbol counts and a frontier
cache; `GameBuilder` is the only place that deals cards. A turn is strictly
placement then draw. Drawing calls `advanceTurn`, the Tybor turn in solo, and the end
trigger check.

### Endgame and spirit declaration

After the final draw the game may set `awaitingSpirit`; `getSpiritChooser()` returns
the first seat with a placed spirit card and no colour. `declareSpirit(kingdom)`
records one colour shared by all of that player's spirit cards, then continues
`finish()`. Players without spirit cards are skipped; there is no skip action for a
player who has one. Objective scoring receives the player's colour and resolves a
spirit card's kingdom only for colour-based objective families. Visible symbols and
Tybor resources ignore spirit cards that have no kingdom.

### Advisor

`GreedyAdvisor` builds `Board` previews instead of copying the whole `Game`, scores
each legal placement once through shared `evaluatedMoves` (used by `suggest` and
`rank`), and keeps the three `Weights` fields (`cardPoints`, `shape`, `near`).
`near` lives inside the partial diagonal/elbow estimator. There is one concrete
advisor; callers depend on `Advisor`.

## Front ends

The terminal renderer composes `Canvas` cells in `Layout` regions and sends the
diff to `Terminal`. Panels redraw the board, market, hand, scores, symbol counts and
objectives; the status line is the last row. The desktop front end reads the same
screen and draws its own cards with `table_art.cpp` (no original card scans are
embedded), a public-domain menu illustration, tiles for market/hand/board, and a
spirit-colour overlay at endgame. It does not add a second rules implementation.

## LAN authority and frame protocol

The host owns `Game`, `Session` and `Recorder`. Clients receive a public waiting
screen while another seat plays and their private active screen on their turn. The
transport is IPv4 TCP with a one-byte type, four-byte big-endian payload length and
a 65,536-byte payload cap. Lobby joins use `CN1`; names must be distinct.

| Message | Direction | Payload |
|---|---|---|
| `J` | client → host | protocol id and player name |
| `L` | host → client | lobby progress |
| `T` / `W` | host → client | active private screen / public waiting screen |
| `K` | active client → host | one key |
| `F` | host → client | final scores |
| `X` | host → client | rejection or room close |

A disconnect or protocol error ends the room; accepted actions are already saved.

## Replay

`replay.txt` stores the seed, ordered seat names and accepted command lines:
`play`, `draw`, `choose` and `spirit`. `applyActions` refuses any illegal line
instead of skipping it. Replaying with the same seed and lines reconstructs the
match deterministically; `dump` exercises this path.

## Build and verification

`build.bat` finds MSVC, compiles with C++17 `/utf-8 /W4 /MT /O2`, embeds desktop
resources with `rc`, links `codex.exe` and `codex-desktop.exe` (GUI libraries:
`user32`, `gdi32`, `gdiplus`, `shlwapi`). The terminal target has no third-party
dependency.

Checks performed during development: terminal `dump`/`replay`, desktop solo play
through endgame and spirit colour selection, LAN loopback matches with 2–4 seats,
and fixed-screen rendering for layout inspection. See the report for results.
