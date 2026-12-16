#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "model.hpp"

namespace codex {

// Recorder: the action log: seed and commands
class Recorder {
public:
    explicit Recorder(std::uint32_t seed, std::vector<std::string> players = {},
                      int level = -1);

    void recordPlay(int player, int handIndex, Side side, Coordinate position);
    void recordDraw(int player, DrawSource source);
    void recordChoice(int optionIndex);
    void recordSpirit(int player, Kingdom kingdom);

    bool save(const std::string& path) const;

private:
    std::uint32_t seed;
    std::vector<std::string> players;
    int level;
    std::vector<std::string> lines;
};

}
