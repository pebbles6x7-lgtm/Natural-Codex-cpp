#include "recommend.hpp"

#include <algorithm>
#include <map>
#include <optional>
#include <vector>

namespace codex {
namespace {

// What the player is building towards: the kingdom the objectives ask for most,
// and whether they want object symbols or kingdom symbols.
struct Plan {
    Symbol main = Symbol::None;
    Symbol wantsObject = Symbol::None;
    bool wantsSymbol = false;
};

std::vector<const Objective*> objectivesOf(const Game& game, int playerIndex,
                                           bool fullInformation) {
    std::vector<const Objective*> list = game.getCommonObjectives();
    const Objective* secret = game.getPlayers()[static_cast<std::size_t>(playerIndex)]
                                  .getSecretObjective();
    if (fullInformation && secret != nullptr) list.push_back(secret);
    return list;
}

int objectiveScore(const Board& board, const std::vector<const Objective*>& objectives) {
    int total = 0;
    for (const Objective* objective : objectives) {
        total += scoreObjective(*objective, board);
    }
    return total;
}

// A run of length r is worth f(r mod 3) of a pattern, so a partial line pulls the search.
double partialDiagonal(const Board& board, const Objective& objective, const Weights& weights) {
    const Symbol kingdom = objective.getFirst();
    const double points = static_cast<double>(objective.getPoints());
    double total = 0.0;
    for (int direction = 0; direction < 2; ++direction) {
        std::map<int, std::vector<const PlacedCard*>> lines;
        for (const PlacedCard& placed : board.getCards()) {
            const Coordinate c = placed.getPosition();
            const int key = direction == 0 ? c.getX() + c.getY() : c.getX() - c.getY();
            lines[key].push_back(&placed);
        }
        for (const auto& entry : lines) {
            std::vector<const PlacedCard*> line = entry.second;
            std::sort(line.begin(), line.end(), [](const PlacedCard* a, const PlacedCard* b) {
                return a->getPosition().getX() < b->getPosition().getX();
            });
            int run = 0;
            const PlacedCard* previous = nullptr;
            for (const PlacedCard* current : line) {
                const std::optional<Kingdom> card = current->getCard()->getKingdom();
                const bool matches = card && symbolOf(*card) == kingdom;
                bool adjacent = false;
                if (previous != nullptr) {
                    const int dx = current->getPosition().getX() - previous->getPosition().getX();
                    const int dy = current->getPosition().getY() - previous->getPosition().getY();
                    adjacent = dx == 1 && (dy == 1 || dy == -1);
                }
                if (matches && adjacent) {
                    ++run;
                } else {
                    if (run % 3 == 2) total += weights.near;
                    run = matches ? 1 : 0;
                }
                previous = current;
            }
            if (run % 3 == 2) total += weights.near;
        }
    }
    return total * points;
}

Symbol armSymbol(const Board& board, const PlacedCard& corner, int direction) {
    const PlacedCard* arm = board.getPlacedCard(
        corner.getPosition() + offsetOf(static_cast<CornerPosition>(direction)));
    if (arm == nullptr) return Symbol::None;
    const std::optional<Kingdom> kingdom = arm->getCard()->getKingdom();
    return kingdom ? symbolOf(*kingdom) : Symbol::None;
}

// A corner of the first colour with two arms, one of each colour, never opposite
// each other. One card is the corner, two cards the corner plus one arm, three the
// whole pattern, which the score already counts.
double partialElbow(const Board& board, const Objective& objective, const Weights& weights) {
    const double points = static_cast<double>(objective.getPoints());
    double total = 0.0;
    for (const PlacedCard& corner : board.getCards()) {
        const std::optional<Kingdom> kingdom = corner.getCard()->getKingdom();
        if (!kingdom || symbolOf(*kingdom) != objective.getFirst()) continue;

        int best = 1;
        for (int a = 0; a < 4; ++a) {
            for (int b = a + 1; b < 4; ++b) {
                if (b == static_cast<int>(opposite(static_cast<CornerPosition>(a)))) continue;
                const Symbol first = armSymbol(board, corner, a);
                const Symbol second = armSymbol(board, corner, b);
                const int forward = 1 + (first == objective.getFirst() ? 1 : 0)
                                      + (second == objective.getSecond() ? 1 : 0);
                const int backward = 1 + (first == objective.getSecond() ? 1 : 0)
                                       + (second == objective.getFirst() ? 1 : 0);
                const int placed = forward > backward ? forward : backward;
                if (placed > best) best = placed;
            }
        }
        if (best == 2) total += weights.near;
    }
    return total * points;
}

double partialOf(const Objective& objective, const Board& board, const Weights& weights) {
    const SymbolCounts& visible = board.getVisibleSymbols();
    const double points = static_cast<double>(objective.getPoints());
    switch (objective.getKind()) {
        case ObjectiveKind::Diagonal:
            return partialDiagonal(board, objective, weights);
        case ObjectiveKind::Elbow:
            return partialElbow(board, objective, weights);
        case ObjectiveKind::KingdomTriples:
            return static_cast<double>(visible.getCount(objective.getFirst()) % 3) / 3.0 * points;
        case ObjectiveKind::ObjectPairs:
            return static_cast<double>(visible.getCount(objective.getFirst()) % 2) / 2.0 * points;
        case ObjectiveKind::ObjectSet: {
            int kinds = 0;
            for (Symbol object : {Symbol::Feather, Symbol::Potion, Symbol::Scroll}) {
                if (visible.getCount(object) > 0) ++kinds;
            }
            return static_cast<double>(kinds) / 3.0 * points;
        }
    }
    return 0.0;
}

double phi(const Board& board, const std::vector<const Objective*>& objectives,
           const Weights& weights) {
    double total = 0.0;
    for (const Objective* objective : objectives) {
        total += partialOf(*objective, board, weights);
    }
    return total;
}

int timesMentioned(const Objective& objective, Symbol kingdom) {
    if (objective.getFirst() == kingdom) return 1;
    if (objective.getSecond() == kingdom) return 1;
    return 0;
}

Plan makePlan(const std::vector<const Objective*>& objectives) {
    Plan plan;
    int bestCount = 0;
    for (Symbol kingdom : {Symbol::Fungi, Symbol::Plant, Symbol::Animal, Symbol::Insect}) {
        int count = 0;
        for (const Objective* objective : objectives) count += timesMentioned(*objective, kingdom);
        if (count > bestCount) {
            bestCount = count;
            plan.main = kingdom;
        }
    }
    for (const Objective* objective : objectives) {
        if (objective->getKind() == ObjectiveKind::ObjectPairs) {
            plan.wantsObject = objective->getFirst();
            plan.wantsSymbol = true;
        }
        if (objective->getKind() == ObjectiveKind::ObjectSet) plan.wantsSymbol = true;
    }
    if (plan.main == Symbol::None) plan.main = Symbol::Fungi;
    return plan;
}

double evaluatePlacement(const Game& game, int playerIndex, int hand, Side side, Coordinate cell,
                         const Weights& weights, const std::vector<const Objective*>& objectives) {
    Game after = game;
    after.playCard(playerIndex, hand, side, cell);

    const std::size_t seat = static_cast<std::size_t>(playerIndex);
    const Board& before = game.getPlayers()[seat].getBoard();
    const Board& now = after.getPlayers()[seat].getBoard();
    const double dCard = static_cast<double>(after.getPlayers()[seat].getScore()
                                             - game.getPlayers()[seat].getScore());
    const double dObjective =
        static_cast<double>(objectiveScore(now, objectives) - objectiveScore(before, objectives));
    const double dShape = phi(now, objectives, weights) - phi(before, objectives, weights);

    return weights.cardPoints * dCard + dObjective + weights.shape * dShape;
}

bool isAvailable(const Game& game, DrawSource source) {
    if (source < DrawSource::ResourceDeck) {
        return game.getCentre()[static_cast<std::size_t>(source)] != nullptr;
    }
    if (source == DrawSource::ResourceDeck) return !game.getResourceDeck().isEmpty();
    return !game.getGoldDeck().isEmpty();
}

double centreValue(const Card* card, const Plan& plan) {
    if (card == nullptr) return 0.0;
    double value = 0.0;
    const std::optional<Kingdom> kingdom = card->getKingdom();
    if (kingdom && symbolOf(*kingdom) == plan.main) value += 1.0;
    value += 0.3 * static_cast<double>(card->getPoints());
    if (plan.wantsObject != Symbol::None) {
        const SymbolCounts counts = symbolsOf(*card, Side::Front);
        if (counts.getCount(plan.wantsObject) > 0) value += 0.5;
    }
    if (plan.wantsSymbol && card->getKind() == CardKind::Resource) value += 0.4;
    return value;
}

DrawSource chooseDraw(const Game& game, const Plan& plan) {
    DrawSource best = DrawSource::ResourceDeck;
    double bestValue = 0.0;
    for (int slot = 0; slot < 4; ++slot) {
        const double value = centreValue(game.getCentre()[static_cast<std::size_t>(slot)], plan);
        if (value > bestValue && isAvailable(game, static_cast<DrawSource>(slot))) {
            bestValue = value;
            best = static_cast<DrawSource>(slot);
        }
    }
    if (bestValue > 0.0) return best;

    // Nothing in the centre helps: take the deck that feeds the plan.
    const DrawSource first = plan.wantsSymbol ? DrawSource::ResourceDeck : DrawSource::GoldDeck;
    const DrawSource second = plan.wantsSymbol ? DrawSource::GoldDeck : DrawSource::ResourceDeck;
    if (isAvailable(game, first)) return first;
    if (isAvailable(game, second)) return second;
    for (int slot = 0; slot < 4; ++slot) {
        if (isAvailable(game, static_cast<DrawSource>(slot))) return static_cast<DrawSource>(slot);
    }
    return first;
}

}   // namespace

Recommendation recommend(const Game& game, int playerIndex, const Weights& weights) {
    const std::vector<const Objective*> objectives = objectivesOf(game, playerIndex, true);
    const Plan plan = makePlan(objectives);

    Recommendation out;
    if (game.getTurnState() == TurnState::Draw) {
        out.source = chooseDraw(game, plan);
        return out;
    }

    const std::size_t seat = static_cast<std::size_t>(playerIndex);
    bool first = true;
    double bestScore = 0.0;
    for (int hand = 0; hand < game.getPlayers()[seat].getHandSize(); ++hand) {
        for (Side side : {Side::Front, Side::Back}) {
            for (Coordinate cell : game.getLegalPlacements(playerIndex, hand, side)) {
                const double score =
                    evaluatePlacement(game, playerIndex, hand, side, cell, weights, objectives);
                if (first || score > bestScore) {
                    first = false;
                    bestScore = score;
                    out.hasPlacement = true;
                    out.handIndex = hand;
                    out.side = side;
                    out.position = cell;
                }
            }
        }
    }
    return out;
}

std::array<double, 4> threatOf(const Game& game, int playerIndex) {
    const Plan plan = makePlan(objectivesOf(game, playerIndex, false));
    std::array<double, 4> scores{};
    for (int slot = 0; slot < 4; ++slot) {
        scores[static_cast<std::size_t>(slot)] =
            centreValue(game.getCentre()[static_cast<std::size_t>(slot)], plan);
    }
    return scores;
}

int chooseSecret(const Game& game, int playerIndex) {
    const std::vector<const Objective*>& options =
        game.getPlayers()[static_cast<std::size_t>(playerIndex)].getSecretOptions();
    int best = 0;
    double bestScore = -1.0;
    for (std::size_t index = 0; index < options.size(); ++index) {
        double score = 0.0;
        for (const Objective* common : game.getCommonObjectives()) {
            for (Symbol kingdom : {Symbol::Fungi, Symbol::Plant, Symbol::Animal, Symbol::Insect}) {
                if (timesMentioned(*options[index], kingdom) > 0 &&
                    timesMentioned(*common, kingdom) > 0) {
                    score += 1.0;
                }
            }
            if (options[index]->getKind() == common->getKind()) score += 1.0;
        }
        if (score > bestScore) {
            bestScore = score;
            best = static_cast<int>(index);
        }
    }
    return best;
}

}   // namespace codex
