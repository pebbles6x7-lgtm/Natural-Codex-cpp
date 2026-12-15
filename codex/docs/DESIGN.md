# Codex Naturalis — Design Reference

Concise developer reference. The full rationale and measurements live in the
submission report; this file records the invariants and extension points that are
easy to break.

## Layers

```
main · library · data          assembly and compiled card data
        │
types ← model ← control ← view
                 ↑
             desktop (separate front end)
```

- `types` depends on no project header.
- `model` depends on `types` only; it never includes control, view, recommend, record or LAN.
- `control` (`Session`) turns keys into model calls and never stores a `Game`.
- `view` is the terminal renderer. `desktop` is a Windows GUI front end; it launches
  `codex.exe`, parses the terminal screen and sends keys back. Card art is drawn by
  `desktop/table_art.cpp`, not loaded from the original game artwork.
- `library` is the only unit that includes generated `data.hpp`. `GameBuilder` still
  receives explicit card and objective tables so tests can inject small ones.

## Model

| Unit | Responsibility |
|---|---|
| `Card` | Immutable, non-copyable base: id, two faces × four corners, base points. |
| `ResourceCard` | Resource card; `kingdom` is `std::optional<Kingdom>`. Empty means spirit card. |
| `GoldCard` | Kingdom, cost and scoring mode on top of `Card`. |
| `StarterCard` | Front permanent symbols, same corners. |
| `Objective` | Id and points; `shapeOf(id)` is the single source of family, colours and direction. |
| `Board` | Placed cards, covered-corner state, visible-symbol counts and cached frontier. |
| `Deck` | Seeded Fisher–Yates shuffle and draw; optional `takeKingdom`. |
| `Player` | Board, hand, secret objective, score and optional spirit colour. |
| `Game` | Turn order, actions, end trigger, spirit declaration order and final scoring. |
| `GameBuilder` | Solo/multiplayer setup; the only place dealing order is implemented. |

Spirit cards are **not** a new subclass. Ids 103–105 are `ResourceCard` objects with
`kingdom == std::nullopt`, 0 points and no cost. `getKind()` still returns
`CardKind::Resource`; `isSpiritCard(const Card&)` is the shared predicate. Both faces
have two hidden corners and two empty corners; the layouts are complementary. A
placed spirit card contributes no permanent symbol and no corner symbol.

Visible symbols are maintained incrementally by `Board`: covered corners stop
counting, permanent symbols always count. Objective scoring is a pure function over
a board plus an optional spirit colour; a spirit card takes the colour chosen by
its owner only for colour-based objective families. It never adds a symbol to the
visible inventory.

### Endgame and spirit colour

`Game` tracks `awaitingSpirit` and `finished`. After the last draw, the game enters
the spirit phase only if some player has a placed spirit card. `getSpiritChooser()`
returns the first seat, in seat order, with a placed spirit card and no colour;
`declareSpirit(Kingdom)` assigns one colour shared by all spirit cards of that
player. The phase is mandatory, not a skip. Once all such players have a colour,
`finish()` adds objective scores. Tybor may take a spirit card from a market column
but gains no resource for it.

Difficulty only changes Tybor's starting score: easy −3, normal 0, hard +3.

## Advisor

`GreedyAdvisor` implements `Advisor`. `Weights` carries `cardPoints`, `shape` and
`near` (defaults 1.0, 1.0, 0.2). One-step evaluation previews a placement on a copied
`Board` instead of copying the whole `Game`. `suggest` and `rank` share
`evaluatedMoves`; `near` is used inside the partial diagonal/elbow estimator. The
advisor only reads public model interfaces.

## Input, replay and LAN

`Session` has three phases (`Observe`, `Place`, `Draw`) and does not store the game.
The spirit colour prompt happens in `main` at the end of play, not as a fourth
`Session` phase. `Recorder` logs `play`, `draw`, `choose` and `spirit` lines; replay
rebuilds the match from the seed and action lines. LAN sends a five-byte header plus
payload; the host keeps the authoritative game and sends each seat its own screen.

## Built outputs

`build.bat` finds MSVC, compiles with C++17 `/utf-8 /W4 /MT /O2`, and produces:

- `bin\codex.exe` — terminal game (all modes, including `text`, `dump`, `replay`, `frame`);
- `bin\codex-desktop.exe` — Windows GUI (needs `user32`, `gdi32`, `gdiplus`, `shlwapi`).

Current catalogue: 105 cards (43 resource including 3 spirit, 40 gold, 6 starters)
and 16 objectives.

## Extension points

| Change | Touch |
|---|---|
| Add an objective | `assets/data.json`; regenerate `skeleton/include/data.hpp`; `shapeOf` for a new family; one score function |
| Add a card | subclass, `data.hpp` entry, `CardKind` if a new kind |
| Add a spirit card | `assets/data.json` `SpiritCards`; regenerate `data.hpp`; no model change |
| Add a turn rule | `Board::canPlace` or `Game::playCard`/`drawCard` |
| Add an advisor | implement `Advisor`; inject into `Session` |
| Add a screen | `renderXxx` in `view.cpp` or a page in `desktop.cpp` |
| Add a log action | `Recorder::recordXxx`, `applyActions` branch, `main` replay |
