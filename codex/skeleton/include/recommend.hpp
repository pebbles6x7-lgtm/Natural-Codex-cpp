#pragma once

#include <array>
#include <vector>

#include "model.hpp"

namespace codex {

// Weights: the three numbers the estimator trades against each other
struct Weights {
    double cardPoints = 1.0;
    double shape = 1.0;
    double near = 0.2;
};

// Recommendation: what an advisor suggests for the seat that is playing
struct Recommendation {
    bool hasPlacement = false;
    int handIndex = 0;
    Side side = Side::Front;
    Coordinate position{0, 0};
    DrawSource source = DrawSource::ResourceDeck;
};

// ScoredMove: one candidate placement with the value the advisor gave it
struct ScoredMove {
    int handIndex = 0;
    Side side = Side::Front;
    Coordinate position{0, 0};
    double score = 0.0;
};

// Advisor: turns a position into a suggestion; the seat's own information only
class Advisor {
public:
    virtual ~Advisor();

    virtual Recommendation suggest(const Game& game, int playerIndex) const = 0;

    virtual std::vector<ScoredMove> rank(const Game& game, int playerIndex) const = 0;

    virtual std::array<double, 6> drawScores(const Game& game, int playerIndex) const = 0;

    virtual std::array<double, 4> threat(const Game& game, int playerIndex) const = 0;

    virtual int chooseSecret(const Game& game, int playerIndex) const = 0;
};

// GreedyAdvisor: one-step evaluation of every legal placement, weighted by Weights
class GreedyAdvisor : public Advisor {
public:
    explicit GreedyAdvisor(const Weights& weights = Weights{});

    Recommendation suggest(const Game& game, int playerIndex) const override;

    std::vector<ScoredMove> rank(const Game& game, int playerIndex) const override;

    std::array<double, 6> drawScores(const Game& game, int playerIndex) const override;

    std::array<double, 4> threat(const Game& game, int playerIndex) const override;

    int chooseSecret(const Game& game, int playerIndex) const override;

    const Weights& getWeights() const;

private:
    Weights weights;
};

double objectiveProgress(const Game& game, int playerIndex, const Objective& objective,
                         const Weights& weights = Weights{});

}
