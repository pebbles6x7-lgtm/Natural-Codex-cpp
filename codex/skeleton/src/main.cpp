#include <algorithm>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "control.hpp"
#include "lan.hpp"
#include "library.hpp"
#include "record.hpp"
#include "view.hpp"

namespace {

constexpr std::uint32_t kSeed = 42u;
constexpr const char* kLogPath = "replay.txt";
using codex::kPlayColumns;
using codex::kPlayRows;

codex::GameBuilder builderFor(std::uint32_t seed) {
    const auto& library = codex::CardLibrary::getInstance();
    return codex::GameBuilder(library.getCards(), library.getObjectives(), seed);
}

codex::SoloLevel kSoloLevel = codex::SoloLevel::Normal;

int toCount(std::string_view line) {
    if (line.size() != 1 || line[0] < '1' || line[0] > '4') return 0;
    return line[0] - '0';
}

std::uint16_t toPort(std::string_view line) {
    if (line.empty()) return codex::kLanPort;
    unsigned value = 0;
    const auto result = std::from_chars(line.data(), line.data() + line.size(), value);
    if (result.ec != std::errc{} || result.ptr != line.data() + line.size() ||
        value == 0 || value > 65535) throw std::runtime_error("port must be 1-65535");
    return static_cast<std::uint16_t>(value);
}

std::string askName(const std::string& label, const std::string& fallback) {
    while (true) {
        std::cout << label << " [" << fallback << "]: " << std::flush;
        std::string name;
        if (!std::getline(std::cin, name)) return {};
        if (name.empty()) return fallback;
        if (codex::validPlayerName(name)) return name;
        std::cout << "Use a printable name of up to 18 UTF-8 bytes.\n";
    }
}

bool waitForWindow(codex::Terminal& terminal) {
    while (terminal.getColumns() < kPlayColumns || terminal.getRows() < kPlayRows) {
        std::cout << "\x1b[2J\x1b[H"
                  << "Enlarge the window to at least " << kPlayColumns << 'x' << kPlayRows
                  << " (now " << terminal.getColumns() << 'x' << terminal.getRows()
                  << "). Any key to retry, Q to quit.\r"
                  << std::flush;
        const char key = terminal.readKey();
        if (key == 'Q' || key == 0) return false;
    }
    return true;
}

void drawMatch(const codex::Game& game, const codex::Session& session,
               const std::string& message, codex::Canvas& canvas) {
    render(game, session, canvas);
    const int row = codex::Layout(canvas.getColumns(), canvas.getRows()).getMessageRow();
    canvas.put(0, row - 1, phaseControls(game, session), codex::Color::Gray);
    if (!game.isFinished() && session.getPhase() == codex::Phase::Draw) {
        const char* sources[] = {"Market 1", "Market 2", "Market 3", "Market 4", "Resources", "Gold"};
        const auto index = static_cast<std::size_t>(session.getDrawSource());
        canvas.put(65, row - 1, std::string("Source: ") + sources[index], codex::Color::Cyan);
    }
    if (!message.empty()) canvas.put(0, row, message, codex::Color::Yellow);
}

int play(codex::Game& game, std::uint32_t seed, codex::Terminal& terminal,
         const std::vector<std::string>& players, codex::LanRoom* room = nullptr) {
    codex::Session session;
    session.beginTurn(game.getCurrentPlayerIndex());
    codex::Recorder recorder(seed, players, players.empty() ? static_cast<int>(kSoloLevel) : -1);
    codex::Canvas local(kPlayColumns, kPlayRows);
    codex::Canvas activeView(kPlayColumns, kPlayRows);
    codex::Canvas waitingView(kPlayColumns, kPlayRows);
    int announcedSeat = -1;
    std::string message, failure;

    try {
        while (!game.isFinished()) {
            const int declarer = game.getSpiritChooser();
            const int chooser = declarer >= 0 ? -1 : game.getSecretChooser();
            const int active = declarer >= 0 ? declarer
                                             : chooser >= 0 ? chooser : game.getCurrentPlayerIndex();
            const bool keyboard = room == nullptr || active == 0;
            if (keyboard && !waitForWindow(terminal)) {
                if (room != nullptr) room->close("The host closed the room.");
                break;
            }
            local.resize(std::max(terminal.getColumns(), kPlayColumns),
                         std::max(terminal.getRows(), kPlayRows));
            if (announcedSeat != active) {
                message.clear();
                if (room == nullptr && !players.empty()) {
                    renderHandoff(players[static_cast<std::size_t>(active)], local);
                    terminal.draw(local);
                    char confirm;
                    do { confirm = terminal.readKey(); }
                    while (confirm != ' ' && confirm != '\r' && confirm != '\n' &&
                           confirm != 'Q' && confirm != 0);
                    if (confirm == 'Q' || confirm == 0) break;
                }
                announcedSeat = active;
            }
            if (declarer >= 0) {
                message =
                    game.getPlayers().at(static_cast<std::size_t>(declarer)).getName() +
                    " spirit card: 1 fungi, 2 plant, 3 animal, 4 insect";
            }
            if (room != nullptr) {
                renderWaiting(game, active, waitingView);
                if (active != 0) drawMatch(game, session, message, activeView);
                room->sendViews(active, activeView, waitingView, false);
            }
            if (keyboard) {
                drawMatch(game, session, message, local);
                terminal.draw(local);
            } else {
                terminal.draw(waitingView);
            }
            const char key = keyboard ? terminal.readKey() : room->readKey(active);
            if (key == 'Q' || key == 0) {
                if (room != nullptr) room->close(players[static_cast<std::size_t>(active)] + " left the room.");
                break;
            }
            if (declarer >= 0) {
                if (key >= '1' && key <= '4') {
                    const auto kingdom = static_cast<codex::Kingdom>(key - '0');
                    game.declareSpirit(kingdom);
                    recorder.recordSpirit(declarer, kingdom);
                }
                continue;
            }
            message = session.handleKey(key, game, recorder);
        }
        if (game.isFinished()) {
            drawMatch(game, session, {}, local);
            terminal.draw(local);
            if (room != nullptr) {
                drawMatch(game, session, {}, activeView);
                room->sendViews(-1, activeView, waitingView, true);
            }
        }
    } catch (const std::exception& error) {
        failure = error.what();
        if (room != nullptr) room->close("Room ended: " + failure);
    }

    const bool saved = recorder.save(kLogPath);
    if (game.isFinished() && failure.empty()) {
        char key;
        do { key = terminal.readKey(); } while (key != 0 && key != 'Q');
    }
    std::cout << "\x1b[0m\x1b[2J\x1b[H";
    for (const std::string& winner : game.getWinners()) {
        std::cout << "winner " << winner << '\n';
    }
    if (!failure.empty()) std::cerr << "Room ended: " << failure << '\n';
    if (saved) std::cout << "Replay saved to " << kLogPath << '\n';
    else std::cerr << "Could not write " << kLogPath << '\n';
    return failure.empty() && saved ? 0 : 1;
}

int runLocal(const std::vector<std::string>& names) {
    codex::Terminal terminal;
    auto builder = builderFor(kSeed);
    const bool solo = names.size() == 1;
    if (solo) builder.withSolo(names.front(), kSoloLevel);
    else builder.withPlayers(names);
    codex::Game game = builder.build();
    return play(game, kSeed, terminal, solo ? std::vector<std::string>{} : names);
}

int runHost(int players, const std::string& name, std::uint16_t port) {
    codex::Terminal terminal;
    if (!waitForWindow(terminal)) return 0;
    codex::LanRoom room(port, name, players);
    const auto seed = static_cast<std::uint32_t>(std::random_device{}());
    codex::Game game = builderFor(seed).withPlayers(room.getNames()).build();
    return play(game, seed, terminal, room.getNames(), &room);
}

void showMenu(codex::Terminal& terminal, bool help) {
    codex::Canvas page(72, 18);
    renderMenu(page, help);
    if (terminal.isInteractive() && terminal.getColumns() >= 72 && terminal.getRows() >= 21) {
        const codex::Canvas blank(72, 18);
        std::cout << "\x1b[0m\x1b[2J\x1b[H" << page.toAnsi(blank) << "\x1b[20;1H";
    } else {
        page.print(std::cout);
    }
}

int runMenu() {
    codex::Terminal terminal;
    while (true) {
        showMenu(terminal, false);
        std::cout << "Select a mode: " << std::flush;
        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "Q" || choice == "q") return 0;
        if (choice == "?") {
            showMenu(terminal, true);
            std::cout << "Press Enter: " << std::flush;
            if (!std::getline(std::cin, choice)) return 0;
            continue;
        }
        try {
            int result;
            if (choice == "H" || choice == "h") {
                std::cout << "Total seats [2-4]: " << std::flush;
                std::string seats, port;
                if (!std::getline(std::cin, seats)) return 0;
                if (toCount(seats) < 2) throw std::runtime_error("choose 2, 3 or 4 seats");
                const std::string name = askName("Host name", "Host");
                if (name.empty()) return 0;
                std::cout << "TCP port [" << codex::kLanPort << "]: " << std::flush;
                if (!std::getline(std::cin, port)) return 0;
                result = runHost(toCount(seats), name, toPort(port));
            } else if (choice == "J" || choice == "j") {
                std::cout << "Host IPv4 address: " << std::flush;
                std::string address, port;
                if (!std::getline(std::cin, address)) return 0;
                std::cout << "TCP port [" << codex::kLanPort << "]: " << std::flush;
                if (!std::getline(std::cin, port)) return 0;
                const std::string name = askName("Player name", "Guest");
                if (name.empty()) return 0;
                result = codex::joinLan(address, toPort(port), name);
            } else {
                const int seats = toCount(choice);
                if (seats == 0) throw std::runtime_error("choose 1-4, H, J, ? or Q");
                std::vector<std::string> names;
                for (int seat = 1; seat <= seats; ++seat) {
                    const std::string label = "Player " + std::to_string(seat);
                    const std::string name = askName(label + " name", label);
                    if (name.empty()) return 0;
                    names.push_back(name);
                }
                if (seats == 1) {
                    std::cout << "Solo difficulty [1 easy, 2 normal, 3 hard]: " << std::flush;
                    std::string level;
                    if (!std::getline(std::cin, level)) return 0;
                    const int picked = toCount(level);
                    kSoloLevel = picked == 1 ? codex::SoloLevel::Easy
                               : picked == 3 ? codex::SoloLevel::Hard
                                             : codex::SoloLevel::Normal;
                }
                result = runLocal(names);
            }
            if (!terminal.isInteractive()) return result;
        } catch (const std::exception& error) {
            std::cerr << '\n' << error.what() << '\n';
        }
        std::cout << "\nPress Enter to return to the menu: " << std::flush;
        if (!std::getline(std::cin, choice)) return 0;
    }
}

}

int main() {
    try {
        return runMenu();
    } catch (const std::exception& error) {
        std::cerr << "Codex Naturalis: " << error.what() << '\n';
        return 1;
    }
}
