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

// A run one card short of a pattern is worth a fraction of it, so the search
// prefers finishing what is nearly done.
double partialDiagonal(const Board& board, const Objective& objective, const Weights& weights) {
    const ObjectiveShape shape = shapeOf(objective);
    const Coordinate step = lineStep(shape.direction);
    const Coordinate back{-step.getX(), -step.getY()};
    int nearly = 0;
    for (const PlacedCard& placed : board.getCards()) {
        if (kingdomOf(*placed.getCard()) != shape.first) continue;
        const PlacedCard* before = board.getPlacedCard(placed.getPosition() + back);
        if (before != nullptr && kingdomOf(*before->getCard()) == shape.first) continue;
        if ((1 + runLength(board, placed.getPosition(), step, shape.first)) % 3 == 2) ++nearly;
    }
    return weights.near * nearly * static_cast<double>(objective.getPoints());
}

// The single card is `second` and the two cards of `first` sit one above the other
// on the side the objective names. Two of the three cards in that arrangement are
// worth a fraction, the whole pattern is already counted by the score.
double partialElbow(const Board& board, const Objective& objective, const Weights& weights) {
    const ObjectiveShape shape = shapeOf(objective);
    const Coordinate column{elbowArms(shape.direction).getX(), 0};
    double total = 0.0;
    for (const PlacedCard& card : board.getCards()) {
        if (kingdomOf(*card.getCard()) != shape.second) continue;

        int placed = 1;
        for (int side = -1; side <= 1; side += 2) {
            const PlacedCard* arm =
                board.getPlacedCard(card.getPosition() + column + Coordinate{0, side});
            if (arm != nullptr && kingdomOf(*arm->getCard()) == shape.first) ++placed;
        }
        if (placed == 2) total += weights.near;
    }
    return total * static_cast<double>(objective.getPoints());
}

double partialOf(const Objective& objective, const Board& board, const Weights& weights) {
    const ObjectiveShape shape = shapeOf(objective);
    const SymbolCounts& visible = board.getVisibleSymbols();
    const double points = static_cast<double>(objective.getPoints());
    switch (shape.kind) {
        case ObjectiveKind::Diagonal:
            return partialDiagonal(board, objective, weights);
        case ObjectiveKind::Elbow:
            return partialElbow(board, objective, weights);
        case ObjectiveKind::KingdomTriples:
            return static_cast<double>(visible.getCount(shape.first) % 3) / 3.0 * points;
        case ObjectiveKind::ObjectPairs:
            return static_cast<double>(visible.getCount(shape.first) % 2) / 2.0 * points;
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
    const ObjectiveShape shape = shapeOf(objective);
    if (shape.first == kingdom) return 1;
    if (shape.second == kingdom) return 1;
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
        const ObjectiveShape shape = shapeOf(*objective);
        if (shape.kind == ObjectiveKind::ObjectPairs) {
            plan.wantsObject = shape.first;
            plan.wantsSymbol = true;
        }
        if (shape.kind == ObjectiveKind::ObjectSet) plan.wantsSymbol = true;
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
        static_cast<double>(objectiveSum(now, objectives) - objectiveSum(before, objectives));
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

std::vector<ScoredMove> recommendAll(const Game& game, int playerIndex, const Weights& weights) {
    std::vector<ScoredMove> moves;
    if (game.getTurnState() == TurnState::Draw) return moves;

    const std::vector<const Objective*> objectives = objectivesOf(game, playerIndex, true);
    const std::size_t seat = static_cast<std::size_t>(playerIndex);
    for (int hand = 0; hand < game.getPlayers()[seat].getHandSize(); ++hand) {
        for (Side side : {Side::Front, Side::Back}) {
            for (Coordinate cell : game.getLegalPlacements(playerIndex, hand, side)) {
                moves.push_back(ScoredMove{
                    hand, side, cell,
                    evaluatePlacement(game, playerIndex, hand, side, cell, weights, objectives)});
            }
        }
    }
    return moves;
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

double objectiveProgress(const Game& game, int playerIndex, const Objective& objective,
                         const Weights& weights) {
    const Player& player = game.getPlayers()[static_cast<std::size_t>(playerIndex)];
    return partialOf(objective, player.getBoard(), weights);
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
            if (shapeOf(*options[index]).kind == shapeOf(*common).kind) score += 1.0;
        }
        if (score > bestScore) {
            bestScore = score;
            best = static_cast<int>(index);
        }
    }
    return best;
}

std::array<double, 6> drawScores(const Game& game, int playerIndex) {
    const Plan plan = makePlan(objectivesOf(game, playerIndex, true));
    std::array<double, 6> out{};
    for (int slot = 0; slot < 4; ++slot) {
        const DrawSource source = static_cast<DrawSource>(slot);
        out[static_cast<std::size_t>(slot)] =
            isAvailable(game, source)
                ? centreValue(game.getCentre()[static_cast<std::size_t>(slot)], plan)
                : -1e9;
    }
    out[4] = isAvailable(game, DrawSource::ResourceDeck) ? 0.0 : -1e9;
    out[5] = isAvailable(game, DrawSource::GoldDeck) ? 0.0 : -1e9;
    return out;
}

}   // namespace codex
