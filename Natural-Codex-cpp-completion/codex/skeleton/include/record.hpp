#pragma once

// Whole game action log. The same seed and the same lines rebuild the same game,
// so a file is a complete record of a session.

#include <cstdint>
#include <string>
#include <vector>

#include "model.hpp"

namespace codex {

class Recorder {
public:
    explicit Recorder(std::uint32_t seed, std::vector<std::string> players = {});

    void recordPlay(int player, int handIndex, Side side, Coordinate position);
    void recordDraw(int player, DrawSource source);
    void recordChoice(int optionIndex);

    const std::vector<std::string>& getLines() const;

    bool save(const std::string& path) const;

private:
    std::uint32_t seed;
    std::vector<std::string> players;
    std::vector<std::string> lines;
};

// False when the file cannot be read.
bool loadActions(const std::string& path, std::uint32_t& seed,
                 std::vector<std::string>& lines, std::vector<std::string>* players = nullptr);

// Applies every action in order. Empty string on success, otherwise the message
// of the first action that failed.
std::string applyActions(Game& game, const std::vector<std::string>& lines);

}   // namespace codex
