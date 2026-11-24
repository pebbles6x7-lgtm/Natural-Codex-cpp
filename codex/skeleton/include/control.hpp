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

    Phase phase;
    int playerIndex;
    int handIndex;
    Side side;
    int focus;
    Coordinate cursor;
    int sourceIndex;
    bool hint;
};

}   // namespace codex
