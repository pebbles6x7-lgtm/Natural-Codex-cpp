# Multiplayer and LAN

The game supports two to four seats in pass-and-play or a LAN room. The host plays
seat 1. Guests fill the remaining seats in the order in which they join.

## Start a room

Build in the `codex` directory using `build.bat`. Pick **H** in the main menu, set the
total number of seats, and share the host's LAN IPv4 address and TCP port with the
guests. Each guest picks **J**, types the address and port, and picks a distinct name
of at most 18 UTF-8 bytes. The default port is `40426`. The match starts when the room is full.

For a test on one computer, open two terminals of at least 100 columns by 30 rows:

```powershell
# First terminal
.\bin\codex.exe host 2 Alice

# Second terminal
.\bin\codex.exe join 127.0.0.1 Bob
```

For a second computer on the same network, enter the host's LAN IPv4 address in
place of `127.0.0.1`. The host accepts TCP connections on the selected port. If Windows
asks whether the game may receive connections, allow the private network used for the match.

Press **Q** on your turn to leave. A player in the lobby or waiting for a turn can
close the client with **Ctrl+C**. If a participant disconnects during the match, the
host closes the room when it detects the loss and saves accepted actions to `replay.txt`.
Restart the room for a new match.

In local pass-and-play, choose 2, 3, or 4 from the main menu. Press Enter or Space on the
handover screen to reveal the next player's view.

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
player Alice
player Bob
choose 0
choose 1
play 0 0 F 3 -1
draw 0 4
play 1 2 B 1 3
draw 1 5
```

`play <player> <handIndex> <F|B> <x> <y>` and `draw <player> <source>` carry the seat explicitly, so
multiplayer logs retain each seat name in the `player` headers above the first action.
`applyActions(Game&, lines)` replays the actions and reports the first forbidden action.
The `replay` command uses the same seed and seat order to rebuild the state.

A UI that wants undo can copy the whole `Game` (`Game` is copyable by design) and keep a stack of
snapshots. A game of 25 rounds is a few hundred kilobytes at most.

## What the UI owns

The model never draws, never reads input, and knows nothing about networks. A front end has to own:

1. **Rendering** - the terminal renderer in `view.cpp` is one implementation; a graphical one can
   read `Player::getBoard()`, `Game::getCentre()` and the objectives and lay them out freely.
2. **Input** - mapping keys or clicks to `(handIndex, Side, Coordinate)` and to a `DrawSource`.
3. **Turn handover** - hiding the previous player's hand is the UI's job; the model hands out all
   hands.
4. **Networking.** The host owns `Game`, receives a key from the active connection and renders
   a separate active or waiting screen for each remote seat. The client displays its assigned
   screen and submits a key only when that screen is interactive. The [design report](CODE_DESIGN.md)
   lists the message types.

## Fairness note for hidden information

The host keeps the full state and private action log. The active view contains the actor's hand
and objectives. The waiting view contains seat names, scores and turn information. All seats receive
final scores at the end of the game. The transport is for a trusted LAN and uses plain TCP.
