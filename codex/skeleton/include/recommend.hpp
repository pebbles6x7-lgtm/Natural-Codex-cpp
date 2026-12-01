#pragma once

#include <array>

#include "model.hpp"

namespace codex {

// The steady weights of the strategy: the printed points, the progress potential and
// the credit a pattern gets when it is one card short. Everything else was measured
// flat and deleted.
struct Weights {
    double cardPoints = 1.0;
    double shape = 1.0;
    double near = 0.2;
};

// A suggestion for the acting player: one placement, or one draw source.
struct Recommendation {
    bool hasPlacement = false;
    int handIndex = 0;
    Side side = Side::Front;
    Coordinate position{0, 0};
    DrawSource source = DrawSource::ResourceDeck;
};

// The best move for a player who can see their own hand and their own secret
// objective.
Recommendation recommend(const Game& game, int playerIndex, const Weights& weights = Weights{});

// One legal placement with the score the strategy gives it. The whole list is what a
// teacher needs: the score of every move, not only the best one.
struct ScoredMove {
    int handIndex = 0;
    Side side = Side::Front;
    Coordinate position{0, 0};
    double score = 0.0;
};

// Every legal placement for a player, scored. Empty in the draw phase.
std::vector<ScoredMove> recommendAll(const Game& game, int playerIndex,
                                     const Weights& weights = Weights{});

// What a player would take from the centre, scored from public information only:
// the two common objectives and the board, never the hand or the secret objective.
// One entry per centre slot; an empty slot scores zero.
std::array<double, 4> threatOf(const Game& game, int playerIndex);

// How far a player has built one objective, in points: what it already scores plus
// the credit for patterns that are one card short. This is the number the strategy
// uses to prefer finishing what is nearly done, exposed so the network can see the
// progress it otherwise has to guess.
double objectiveProgress(const Game& game, int playerIndex, const Objective& objective,
                         const Weights& weights = Weights{});

// The secret objective a player should keep out of the two they were dealt.
int chooseSecret(const Game& game, int playerIndex);

// The value of each of the six draw sources, in `DrawSource` order. An unavailable
// source scores very low, so a softmax over these numbers is a usable teacher.
std::array<double, 6> drawScores(const Game& game, int playerIndex);

}   // namespace codex
