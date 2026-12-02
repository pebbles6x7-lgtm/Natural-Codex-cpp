#pragma once

// Input layer. Session stores no candidates; it asks the game.

#include <iosfwd>
#include <string>
#include <utility>
#include <vector>

#include "model.hpp"
#include "record.hpp"

namespace codex {

// Key codes used by Session: 'U' 'D' 'L' 'R' are the arrows.
class Session {
public:
    Session();

    Phase getPhase() const;
    int getPlayerIndex() const;
    int getHandIndex() const;
    Side getSide() const;
    Coordinate getCursor() const;
    DrawSource getDrawSource() const;
    bool getHint() const;
    bool getChoosingSpirit() const;

    // The card or objective under the observe cursor; at most one is set.
    const Card* getFocusedCard(const Game& game) const;
    const Objective* getFocusedObjective(const Game& game) const;

    std::vector<Coordinate> getCandidates(const Game& game) const;

    void beginTurn(int playerIndex);

    std::string handleKey(char key, Game& game, Recorder& recorder);

private:
    void moveFocus(const Game& game, int delta);

    // What the observe cursor points at; both halves null when there is nothing.
    std::pair<const Card*, const Objective*> focusAt(const Game& game) const;

    // One function per phase: a key means something different in each of them.
    std::string observeKey(char key, Game& game, Recorder& recorder);
    std::string placeKey(char key, Game& game, Recorder& recorder);
    std::string drawKey(char key, Game& game, Recorder& recorder);

    // Start placing the card at a hand index, or say why it cannot be placed.
    std::string startPlacement(Game& game, int handIndex);

    // Keep the cursor on a legal cell after the side changed under it.
    void reanchor(const std::vector<Coordinate>& candidates);

    Phase phase;
    int playerIndex;
    int handIndex;
    Side side;
    int focus;
    Coordinate cursor;
    int sourceIndex;
    bool hint;
    bool choosingSpirit;
};

}   // namespace codex
