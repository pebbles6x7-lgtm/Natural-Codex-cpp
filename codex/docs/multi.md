# Multi-player integration

The rules layer has supported any number of players from the beginning: `GameBuilder` takes a
vector of names, `getCurrentPlayerIndex()` says whose turn it is, and `getWinners()` returns all
players tied at the best score. What is single-seat today is the terminal UI, not the game.

This document is the contract for a UI that wants to drive a multi-player game. It is written for
whoever builds the graphical or networked front end; nothing here asks you to touch the rules.

## What the model gives you

```cpp
// model.hpp
static Game create(const std::vector<std::unique_ptr<Card>>& cards,
                   const std::vector<Objective>& objectives,
                   const std::vector<std::string>& names,
                   std::uint32_t seed);                      // line 272

int getCurrentPlayerIndex() const;                            // line 293
int getTurnIndex() const;                                     // line 294
TurnState getTurnState() const;                               // line 299  Place or Draw
bool isFinished() const;                                      // line 300
std::vector<std::string> getWinners() const;                  // line 306

const std::vector<Player>& getPlayers() const;                 // line 292
const std::array<const Card*, 4>& getCentre() const;           // line 295
const std::vector<const Objective*>& getCommonObjectives() const;  // line 296

std::vector<Coordinate> getLegalPlacements(int playerIndex, int handIndex, Side side) const;
void playCard(int playerIndex, int handIndex, Side side, Coordinate position);  // line 311
void drawCard(int playerIndex, DrawSource source);                             // line 312

int getSecretChooser() const;                                 // line 289  -1 when nobody is left
void chooseSecretObjective(int optionIndex);                  // line 290
```

`Player` exposes `getName()`, `getScore()`, `getBoard()`, `getHand()` (three cards), `getHandCard(i)`,
`getSecretOptions()` (two cards) and `getSecretObjective()`.

## The loop a UI runs

```cpp
codex::GameBuilder builder(data::cards(), data::objectives(), seed);
builder.withPlayers(names);
codex::Game game = builder.build();

while (true) {
    // 1. Pre-game: every player keeps one of two secret objectives, in seat order.
    if (game.getSecretChooser() >= 0) {
        int chooser = game.getSecretChooser();
        // show player[chooser].getSecretOptions(), ask for 0 or 1
        game.chooseSecretObjective(choice);
        continue;
    }

    if (game.isFinished()) break;

    // 2. Whose turn, and which half of it.
    int me = game.getCurrentPlayerIndex();
    if (game.getTurnState() == TurnState::Place) {
        std::vector<Coordinate> cells = game.getLegalPlacements(me, handIndex, side);
        // ask the UI for a cell out of exactly this list
        game.playCard(me, handIndex, side, cell);
    } else {
        game.drawCard(me, source);   // one of the six DrawSource values
    }
}
```

Two things to respect:

- **Ask for a move, never validate one.** `getLegalPlacements` is the complete list; anything else
  makes `playCard` throw. Do not re-implement the anchor or cost rules in the UI.
- **Both halves of a turn are mandatory.** A turn is one placement and then one draw. The rules
  layer refuses a draw before a placement (`play a card first`) and refuses a second placement
  (`you already played this turn`).

A complete working driver is `tools/multi.cpp` (build with `tools\build_multi.bat`, run
`bin\multi.exe 2 10` for ten two-player games). It plays the first legal move for every seat with no
strategy at all, which makes it the smallest possible example of the loop above, and it doubles as a
smoke test that an N-player game always terminates.

## Errors

Every illegal player action throws `Exception`, whose `getInfo()` is a short English sentence meant
to be shown as a status line: `it is not your turn`, `you already played this turn`,
`you cannot place the card there`, `play a card first`, `that slot is empty`, `that deck is empty`.

```cpp
try {
    game.playCard(me, hand, side, cell);
} catch (const Exception& error) {
    status = error.getInfo();   // the game state is unchanged
}
```

The state is unchanged because every check happens before the first mutation. A UI can therefore
catch, show, and let the player try again.

## End of the game

Two triggers: a player reaches 20 points, or both decks are empty. The game does not stop at once.
The current round is finished and then every player takes one last turn; `isFinished()` turns true
when that is over, and `getWinners()` returns the names of the best-scoring players (empty before
the game ends).

Note the asymmetry, because it is in the rules and not in the code: the player who triggers the end
has already used this round's turn, so they get one fewer remaining turn than the others. That is
why seat order matters and why the UI should show the trigger clearly when it happens.

## Determinism and replay

The whole game is a pure function of `seed` plus the ordered action log. `record.hpp` writes and
reads that log:

```
seed 42
choose 0
play 0 0 F 3 -1
draw 0 4
play 1 2 B 1 3
draw 1 5
```

`play <player> <handIndex> <F|B> <x> <y>` and `draw <player> <source>` carry the seat explicitly, so
multi-player logs need no format change. `applyActions(Game&, lines)` replays them and throws on the
first forbidden action, which makes the log usable as a regression test: a saved game replays to an
identical state on every platform, because the only randomness is the seeded shuffle inside `Deck`.

A UI that wants undo can copy the whole `Game` (`Game` is copyable by design) and keep a stack of
snapshots. A game of 25 rounds is a few hundred kilobytes at most.

## What the UI owns

The model never draws, never reads input, and knows nothing about networks. A front end has to own:

1. **Rendering** - the terminal renderer in `view.cpp` is one implementation; a graphical one can
   read `Player::getBoard()`, `Game::getCentre()` and the objectives and lay them out freely.
2. **Input** - mapping keys or clicks to `(handIndex, Side, Coordinate)` and to a `DrawSource`.
3. **Turn handover** - hiding the previous player's hand is the UI's job; the model hands out all
   hands.
4. **Networking**, if any. The cheapest correct design is to ship actions, not state: the host owns
   the `Game` and broadcasts the log lines it accepts, and each client replays them. The log is
   already exactly that message format, and the seeded shuffle makes every client agree.

## Fairness note for hidden information

The rules layer gives every caller full access to every hand and to the deck contents. A networked
or hot-seat UI must enforce what a player is allowed to see: their own hand, the centre, both
boards, deck sizes and scores. Nothing enforces this for you, and any client built on the same
interface sees whatever the interface chooses to expose.
