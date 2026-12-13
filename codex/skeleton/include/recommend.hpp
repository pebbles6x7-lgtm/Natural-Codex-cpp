#pragma once

#include <array>

#include "model.hpp"

namespace codex {

// Weights: the three numbers the estimator trades against each other
struct Weights {
    double cardPoints = 1.0;
    double shape = 1.0;
    double near = 0.2;
};

// Recommendation: what the estimator suggests for the seat that is playing
struct Recommendation {
    bool hasPlacement = false;
    int handIndex = 0;
    Side side = Side::Front;
    Coordinate position{0, 0};
    DrawSource source = DrawSource::ResourceDeck;
};

Recommendation recommend(const Game& game, int playerIndex, const Weights& weights = Weights{});

// ScoredMove: one candidate placement with the value the estimator gave it
struct ScoredMove {
    int handIndex = 0;
    Side side = Side::Front;
    Coordinate position{0, 0};
    double score = 0.0;
};

std::vector<ScoredMove> recommendAll(const Game& game, int playerIndex,
                                     const Weights& weights = Weights{});

std::array<double, 4> threatOf(const Game& game, int playerIndex);

double objectiveProgress(const Game& game, int playerIndex, const Objective& objective,
                         const Weights& weights = Weights{});

int chooseSecret(const Game& game, int playerIndex);

std::array<double, 6> drawScores(const Game& game, int playerIndex);

}
