# Codex Naturalis Code Design

LO02 · C++17 · Implementation report

The application supports solo play against Tybor, local pass-and-play for two to four seats, and LAN play for two to four seats including the host. All three modes use the same rules engine and terminal renderer. LAN play moves keyboard input and the rendered view across a TCP connection while keeping the game state on the host.

## Architecture

![UML class diagram for the application, transport and domain model](CODE_DESIGN_UML.svg)

[Editable Draw.io class diagram](CODE_DESIGN_UML.drawio). Multiplicities at association ends show how many instances a single instance at the opposite end can reference or contain.

| Unit | Responsibility |
|---|---|
| `types` | Coordinates, symbols, phases and other values shared by the model. |
| `CardLibrary` and `GameBuilder` | Provide the card catalogue and construct a seeded solo or multiplayer game. The catalogue outlives all card references. |
| `Game`, `Player`, `Board`, `Deck` | Hold rules and game state. `Game` orders actions and scores the match. `Board` owns each player's placements and legal frontier. |
| `Session` | Translates keyboard input into objective choice, placement or draw. It tracks selection, cursor and interaction phase. |
| `Terminal`, `Canvas`, `Layout` | Read keys, paint cells, and arrange the board and side panel. The outer loop chooses which view a seat is allowed to see. |
| `LanRoom` and `joinLan` | Bind a connection to each remote seat. Exchange input and rendered screens with the host. |
| `Recorder` | Stores accepted actions in sequence and saves the seed and, for multiplayer, the ordered seat names. |

`main.cpp` coordinates these units. The model has no dependency on terminal input or sockets. See the [class reference](CLASS_DESIGN.md) for the existing rules classes and [LAN user guide](multi.md) for room setup.

## Turn flow

1. `GameBuilder` builds the decks, player boards and initial hands. Until all players have selected an objective, `getSecretChooser()` determines the active seat.
2. During normal play `getCurrentPlayerIndex()` determines the active seat. The actor selects a card and uses the placement locations returned by the model.
3. `Session::handleKey` submits a confirmed placement or draw to `Game`. `Recorder` appends actions that the model accepted. An invalid choice, such as an empty draw source, is shown in the actor's status line.
4. A successful draw advances the turn. Local multiplayer displays a keyboard handover screen before revealing the next player's view. LAN multiplayer sends the active screen only to the socket for the current seat.
5. At the end of the game the host shows and sends the final scores and all tied winners. The host or local game writes `replay.txt` when the match ends or is exited.

## LAN authority and frame protocol

The host machine holds the authoritative `Game`, `Session` and `Recorder`. Each client receives a waiting screen with public scores while another seat is playing. During its own turn it receives the same terminal view it would see locally, including its own cards and objectives. The host keeps the shuffled decks, seed and action log locally.

The transport uses an IPv4 TCP connection. Each message has a one-byte type, a four-byte big-endian payload length, and a payload capped at 65,536 bytes. Lobby joins use the `CN1` protocol identifier and require distinct names. Once all seats are filled, the game starts. The listener is closed when the lobby completes.

| Message | Direction | Payload |
|---|---|---|
| `J` | Client to host | Protocol identifier and player name. |
| `L` | Host to client | Lobby progress. |
| `T` / `W` | Host to client | Active private screen / public waiting screen. |
| `K` | Active client to host | One key. The host maps the key through `Session`. |
| `F` | Host to client | Shared final scores. |
| `X` | Host to client | Rejection or room close message. |

Failed, closed or invalid connections during a match end the room. The host saves the actions already accepted. A disconnected player can join a new room. This implementation is intended for a trusted LAN using direct IPv4 entry and a shared TCP port.

## Terminal interface

The main screen offers solo, pass-and-play, LAN host, LAN join, and controls. During a match, the header shows the turn, actor, and interaction phase, and the footer lists relevant controls. The board scrolls toward the selected placement or inspected card as it grows. Clipping keeps board cells out of the header, market, and side panel.

Local play adapts to terminal dimensions. Remote frames use a fixed 100 × 30 layout so both host and client agree on cell positions. Each remote client receives a full view for its role, and the client accepts printable UTF-8 plus the cursor and color sequences used by the renderer.

## Windows desktop interface

`codex-desktop.exe` runs `codex.exe` as a child process. `MatchProcess` exchanges input and output through anonymous pipes. `Screen` converts the game engine's text and cursor updates into a cell grid. The Win32 window uses this grid to draw clickable hand and market slots, objective cards, room and handover screens, and phase-specific controls. The engine validates the same keys whether they come from the desktop buttons or the terminal keyboard. LAN privacy remains the host's responsibility.

## Replay and verification

A replay with `player` headers rebuilds the original multiplayer seats. Older solo logs still load with the seed and action lines alone. The log is a reproduction aid for the host and includes the seed and private choices.

- Built on Windows with the Visual Studio 2022 compiler and the repository build script.
- Completed LAN matches with two, three and four seats over loopback. Each match covered private objective selection, round rotation, placement, draw, final score delivery and replay.
- Checked that waiting frames omit other players' hands and objective choices, and that all remote seats received identical final results.
- Checked the local handover sequence and solo `dump`/`replay` workflow.
- Exercised desktop mouse controls through objective selection, placing a card and choosing a draw source. Checked all four pass-and-play handovers and a two-window LAN match through the first remote turn.
