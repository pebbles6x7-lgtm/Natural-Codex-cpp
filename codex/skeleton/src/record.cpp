#include "record.hpp"

#include <fstream>
#include <sstream>
#include <utility>

namespace codex {

namespace {

std::string sideLetter(Side side) { return side == Side::Front ? "F" : "B"; }

}

Recorder::Recorder(std::uint32_t seed, std::vector<std::string> players, int level)
    : seed(seed), players(std::move(players)), level(level) {}

void Recorder::recordPlay(int player, int handIndex, Side side, Coordinate position) {
    std::ostringstream line;
    line << "play " << player << ' ' << handIndex << ' ' << sideLetter(side) << ' '
         << position.getX() << ' ' << position.getY();
    lines.push_back(line.str());
}

void Recorder::recordDraw(int player, DrawSource source) {
    std::ostringstream line;
    line << "draw " << player << ' ' << static_cast<int>(source);
    lines.push_back(line.str());
}

void Recorder::recordChoice(int optionIndex) {
    lines.push_back("choose " + std::to_string(optionIndex));
}

void Recorder::recordSpirit(int player, Kingdom kingdom) {
    lines.push_back("spirit " + std::to_string(player) + ' ' +
                    std::to_string(static_cast<int>(kingdom)));
}

bool Recorder::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;

    out << "seed " << seed << '\n';
    for (const auto& player : players) out << "player " << player << '\n';
    if (level >= 0) out << "level " << level << '\n';
    for (const std::string& line : lines) {
        out << line << '\n';
    }
    return static_cast<bool>(out);
}

}
