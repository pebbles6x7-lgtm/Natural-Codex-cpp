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

void Recorder::recordSpirit(int player, std::optional<Kingdom> kingdom) {
    lines.push_back("spirit " + std::to_string(player) + ' ' +
                    (kingdom ? std::to_string(static_cast<int>(*kingdom)) : std::string("none")));
}

const std::vector<std::string>& Recorder::getLines() const { return lines; }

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

bool loadActions(const std::string& path, std::uint32_t& seed,
                 std::vector<std::string>& lines, std::vector<std::string>* players,
                 int* level) {
    std::ifstream in(path);
    if (!in) return false;

    lines.clear();
    if (players != nullptr) players->clear();
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (line.rfind("seed ", 0) == 0) {
            seed = static_cast<std::uint32_t>(std::stoul(line.substr(5)));
            continue;
        }
        if (line.rfind("player ", 0) == 0) {
            if (players != nullptr) players->push_back(line.substr(7));
            continue;
        }
        if (line.rfind("level ", 0) == 0) {
            if (level != nullptr) *level = std::stoi(line.substr(6));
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

        if (kind == "choose") {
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
        } else if (kind == "spirit") {
            int player = 0;
            std::string kingdom;
            in >> player >> kingdom;
            if (!in) return "malformed line: " + line;
            try {
                if (kingdom == "none") {
                    game.skipSpirit();
                } else {
                    const int value = std::stoi(kingdom);
                    if (!isKingdom(static_cast<Symbol>(value))) return "bad kingdom: " + line;
                    game.declareSpirit(static_cast<Kingdom>(value));
                }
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

}
