#pragma once

#include <iosfwd>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "model.hpp"
#include "recommend.hpp"
#include "record.hpp"

namespace codex {

// Session: the input state of the seat at the keyboard: phase, focus, cursor, side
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

    const Advisor& getAdvisor() const;

    const Card* getFocusedCard(const Game& game) const;
    const Objective* getFocusedObjective(const Game& game) const;

    std::vector<Coordinate> getCandidates(const Game& game) const;

    void beginTurn(int playerIndex);

    std::string handleKey(char key, Game& game, Recorder& recorder);

private:

    std::shared_ptr<const Advisor> advisor;

    void moveFocus(const Game& game, int delta);

    std::pair<const Card*, const Objective*> focusAt(const Game& game) const;

    std::string observeKey(char key, Game& game);
    std::string placeKey(char key, Game& game, Recorder& recorder);
    std::string drawKey(char key, Game& game, Recorder& recorder);

    std::string startPlacement(Game& game, int handIndex);

    void reanchor(const std::vector<Coordinate>& candidates);

    Phase phase;
    int playerIndex;
    int handIndex;
    Side side;
    int focus;
    Coordinate cursor;
    int sourceIndex;
    bool hint;
};

}
