#include "control.hpp"

#include <ostream>

namespace codex {

namespace {

// The four centre slots and the two decks, in the order the player cycles them.
constexpr int kDrawSources = 6;

// Nearest candidate in the given direction: prefer the one that stays close to
// the current row or column, so the cursor never leaves the legal positions.
Coordinate step(const std::vector<Coordinate>& candidates, Coordinate from, char direction) {
    const int signX = direction == 'R' ? 1 : direction == 'L' ? -1 : 0;
    const int signY = direction == 'D' ? 1 : direction == 'U' ? -1 : 0;

    Coordinate best = from;
    int bestCost = -1;
    for (Coordinate candidate : candidates) {
        const int dx = candidate.getX() - from.getX();
        const int dy = candidate.getY() - from.getY();
        const int along = dx * signX + dy * signY;
        if (along <= 0) continue;

        // Distance off the line the player is travelling along.
        const int across = dx * signY + dy * signX;
        const int cost = along + (across < 0 ? -across : across) * 4;
        if (bestCost < 0 || cost < bestCost) {
            bestCost = cost;
            best = candidate;
        }
    }
    return best;
}

struct FocusItem {
    const Card* card = nullptr;
    const Objective* objective = nullptr;
};

// Everything the player may look at: hand, centre, board, then the objectives.
std::vector<FocusItem> buildFocus(const Game& game, int playerIndex) {
    std::vector<FocusItem> items;
    const Player& player = game.getPlayers()[static_cast<std::size_t>(playerIndex)];

    for (int i = 0; i < player.getHandSize(); ++i) {
        items.push_back({player.getHandCard(i), nullptr});
    }
    for (int i = 0; i < 4; ++i) {
        const Card* card = game.getCentre()[static_cast<std::size_t>(i)];
        if (card != nullptr) items.push_back({card, nullptr});
    }
    for (const PlacedCard& placed : player.getBoard().getCards()) {
        items.push_back({placed.getCard(), nullptr});
    }
    for (const Objective* objective : game.getCommonObjectives()) {
        items.push_back({nullptr, objective});
    }
    if (player.getSecretObjective() != nullptr) {
        items.push_back({nullptr, player.getSecretObjective()});
    }
    return items;
}

Side flip(Side side) { return side == Side::Front ? Side::Back : Side::Front; }

}   // namespace

Session::Session()
    : phase(Phase::Observe),
      playerIndex(0),
      handIndex(0),
      side(Side::Front),
      focus(0),
      cursor(0, 0),
      sourceIndex(0),
      hint(false),
      choosingSpirit(false) {}

Phase Session::getPhase() const { return phase; }

int Session::getPlayerIndex() const { return playerIndex; }

int Session::getHandIndex() const { return handIndex; }

Side Session::getSide() const { return side; }

Coordinate Session::getCursor() const { return cursor; }

DrawSource Session::getDrawSource() const {
    return static_cast<DrawSource>(sourceIndex);
}

bool Session::getHint() const { return hint; }

bool Session::getChoosingSpirit() const { return choosingSpirit; }

const Card* Session::getFocusedCard(const Game& game) const {
    return focusAt(game).first;
}

const Objective* Session::getFocusedObjective(const Game& game) const {
    return focusAt(game).second;
}

std::pair<const Card*, const Objective*> Session::focusAt(const Game& game) const {
    const std::vector<FocusItem> items = buildFocus(game, playerIndex);
    if (items.empty()) return {nullptr, nullptr};
    const FocusItem& item = items[static_cast<std::size_t>(focus) % items.size()];
    return {item.card, item.objective};
}

std::vector<Coordinate> Session::getCandidates(const Game& game) const {
    return game.getLegalPlacements(playerIndex, handIndex, side);
}

void Session::beginTurn(int index) {
    playerIndex = index;
    phase = Phase::Observe;
    handIndex = 0;
    side = Side::Front;
    focus = 0;
    sourceIndex = 0;
    choosingSpirit = false;
}

void Session::moveFocus(const Game& game, int delta) {
    const int count = static_cast<int>(buildFocus(game, playerIndex).size());
    if (count == 0) return;
    focus = (focus + delta % count + count) % count;
}

std::string Session::handleKey(char key, Game& game, Recorder& recorder) {
    if (key == 0) return {};

    // Keys that mean the same thing whatever the phase.
    if (key == 'h') {
        hint = !hint;
        return {};
    }

    // Nothing else can happen until everybody has picked a secret objective.
    if (game.getSecretChooser() >= 0) {
        if (key != '1' && key != '2') return {};
        game.chooseSecretObjective(key - '1');
        recorder.recordChoice(key - '1');
        return {};
    }

    switch (phase) {
        case Phase::Observe: return observeKey(key, game, recorder);
        case Phase::Place:   return placeKey(key, game, recorder);
        case Phase::Draw:    return drawKey(key, game, recorder);
    }
    return {};
}

std::string Session::observeKey(char key, Game& game, Recorder& recorder) {
    // The spirit is spent before a card is placed, so its choice lives here and not in
    // the placement table: 's' opens it and the digits then say which hand card takes it.
    if (choosingSpirit) {
        if (key == 's' || key == 'w') {
            choosingSpirit = false;
            return {};
        }
        if (key < '1' || key > '3') return {};
        const int index = key - '1';
        try {
            game.useSpirit(playerIndex, index);
        } catch (const Exception& error) {
            return error.getInfo();
        }
        recorder.recordSpirit(playerIndex, index);
        choosingSpirit = false;
        return std::string("your spirit is on hand card ") + static_cast<char>('1' + index);
    }

    if (key == 's') {
        if (!game.canUseSpirit(playerIndex)) return "your spirit is already spent";
        choosingSpirit = true;
        return "press 1-3 to spend your spirit on a hand card, s to cancel";
    }

    if (key == 'L' || key == 'U') {
        moveFocus(game, -1);
        return {};
    }
    if (key == 'R' || key == 'D') {
        moveFocus(game, 1);
        return {};
    }
    if (key == 'r') {
        side = flip(side);
        return {};
    }
    if (key < '1' || key > '3') return {};
    return startPlacement(game, key - '1');
}

std::string Session::startPlacement(Game& game, int index) {
    handIndex = index;
    const Player& player = game.getPlayers()[static_cast<std::size_t>(playerIndex)];
    const Card* card = player.getHandCard(handIndex);
    if (side == Side::Front && !card->canPay(player.getBoard().getVisibleSymbols())) {
        return "you cannot pay for this card, press r to play it face down";
    }
    const std::vector<Coordinate> candidates = getCandidates(game);
    if (candidates.empty()) return "no free corner to attach this card";
    cursor = candidates.front();
    phase = Phase::Place;
    return {};
}

std::string Session::placeKey(char key, Game& game, Recorder& recorder) {
    if (key == 'w' || (key >= '1' && key <= '3')) {
        phase = Phase::Observe;
        return {};
    }
    if (key == ' ') {
        try {
            game.playCard(playerIndex, handIndex, side, cursor);
        } catch (const Exception& error) {
            return error.getInfo();
        }
        recorder.recordPlay(playerIndex, handIndex, side, cursor);
        phase = Phase::Draw;
        sourceIndex = 0;
        return {};
    }

    const bool flipped = key == 'r';
    const bool moved = key == 'L' || key == 'R' || key == 'U' || key == 'D';
    if (!flipped && !moved) return {};
    if (flipped) side = flip(side);

    const std::vector<Coordinate> candidates = getCandidates(game);
    if (candidates.empty()) return {};
    if (flipped) {
        reanchor(candidates);
    } else {
        cursor = step(candidates, cursor, key);
    }
    return {};
}

void Session::reanchor(const std::vector<Coordinate>& candidates) {
    // Flipping the side can rule the cursor out; the first candidate is always legal.
    if (std::find(candidates.begin(), candidates.end(), cursor) == candidates.end()) {
        cursor = candidates.front();
    }
}

std::string Session::drawKey(char key, Game& game, Recorder& recorder) {
    if (key == 'L' || key == 'U') {
        sourceIndex = (sourceIndex + kDrawSources - 1) % kDrawSources;
        return {};
    }
    if (key == 'R' || key == 'D') {
        sourceIndex = (sourceIndex + 1) % kDrawSources;
        return {};
    }
    if (key != ' ') return {};
    try {
        game.drawCard(playerIndex, static_cast<DrawSource>(sourceIndex));
    } catch (const Exception& error) {
        return error.getInfo();
    }
    recorder.recordDraw(playerIndex, static_cast<DrawSource>(sourceIndex));
    beginTurn(game.getCurrentPlayerIndex());
    return {};
}


}   // namespace codex
