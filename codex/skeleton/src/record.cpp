#include "record.hpp"

#include <fstream>
#include <sstream>

namespace codex {

namespace {

std::string sideLetter(Side side) { return side == Side::Front ? "F" : "B"; }

}   // namespace

Recorder::Recorder(std::uint32_t seed) : seed(seed) {}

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

void Recorder::recordSpirit(int player, int handIndex) {
    lines.push_back("spirit " + std::to_string(player) + ' ' + std::to_string(handIndex));
}

void Recorder::recordChoice(int optionIndex) {
    lines.push_back("choose " + std::to_string(optionIndex));
}

const std::vector<std::string>& Recorder::getLines() const { return lines; }

bool Recorder::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;

    out << "seed " << seed << '\n';
    for (const std::string& line : lines) {
        out << line << '\n';
    }
    return true;
}

bool loadActions(const std::string& path, std::uint32_t& seed,
                 std::vector<std::string>& lines) {
    std::ifstream in(path);
    if (!in) return false;

    lines.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (line.rfind("seed ", 0) == 0) {
            seed = static_cast<std::uint32_t>(std::stoul(line.substr(5)));
            continue;
        }
        lines.push_back(line);
    }
    return true;
}

std::string applyActions(Game& game, const std::vector<std::string>& lines) {
    for (const std::string& line : lines) {
        std::istringstream in(line);
        std::string kind;
        in >> kind;

        if (kind == "spirit") {
            int player = 0;
            int handIndex = 0;
            in >> player >> handIndex;
            if (!in) return "malformed line: " + line;
            try {
                game.useSpirit(player, handIndex);
            } catch (const Exception& error) {
                return error.getInfo();
            }
        } else if (kind == "choose") {
            int option = 0;
            in >> option;
            if (!in) return "malformed line: " + line;
            try {
                game.chooseSecretObjective(option);
            } catch (const Exception& error) {
                return error.getInfo();
            }
        } else if (kind == "play") {
            int player = 0;
            int handIndex = 0;
            std::string side;
            int x = 0;
            int y = 0;
            in >> player >> handIndex >> side >> x >> y;
            if (!in) return "malformed line: " + line;
            const Side face = side == "B" ? Side::Back : Side::Front;
            try {
                game.playCard(player, handIndex, face, Coordinate{x, y});
            } catch (const Exception& error) {
                return error.getInfo();
            }
        } else if (kind == "draw") {
            int player = 0;
            int source = 0;
            in >> player >> source;
            if (!in) return "malformed line: " + line;
            try {
                game.drawCard(player, static_cast<DrawSource>(source));
            } catch (const Exception& error) {
                return error.getInfo();
            }
        } else {
            return "unknown action: " + line;
        }
    }
    return {};
}

}   // namespace codex
