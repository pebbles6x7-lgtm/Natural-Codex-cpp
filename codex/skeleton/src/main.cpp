#include <iomanip>
#include <map>
#include <sstream>
#include <cctype>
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

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {

constexpr std::uint32_t kSeed = 42u;
constexpr const char* kLogPath = "replay.txt";
using codex::kPlayColumns;
using codex::kPlayRows;

codex::GameBuilder builderFor(std::uint32_t seed) {
    const auto& library = codex::CardLibrary::getInstance();
    return codex::GameBuilder(library.getCards(), library.getObjectives(), seed);
}

int runGlyphs() {
    struct Entry {
        const char* glyph;
        const char* name;
    };
    const Entry icons[] = {
        {"\U0001F344", "fungi mushroom"}, {"\U0001F33F", "plant herb"},
        {"\U0001F98B", "animal butterfly"}, {"\U0001F41B", "insect bug"},
        {"\U0001F58B", "feather pen"},      {"\U0001F9EA", "potion tube"},
        {"\U0001F4DC", "scroll"},
    };
    for (const Entry& entry : icons) {
        std::cout << '[' << entry.glyph << "] " << entry.name << '\n';
    }
    return 0;
}

codex::SoloLevel kSoloLevel = codex::SoloLevel::Normal;

const char* levelName(codex::SoloLevel level) {
    switch (level) {
        case codex::SoloLevel::Easy: return "easy";
        case codex::SoloLevel::Hard: return "hard";
        default: return "normal";
    }
}

int runDump() {
    codex::Game game = codex::GameBuilder(
                            codex::CardLibrary::getInstance().getCards(),
                            codex::CardLibrary::getInstance().getObjectives(), kSeed)
                            .withSolo("player")
                            .build();

    codex::Session session;
    session.beginTurn(game.getCurrentPlayerIndex());
    codex::Recorder recorder(kSeed);

    session.handleKey('1', game, recorder);

    for (int guard = 0; guard < 400 && !game.isFinished(); ++guard) {
        const int declarer = game.getSpiritChooser();
        if (declarer >= 0) {
            game.declareSpirit(codex::Kingdom::Fungi);
            recorder.recordSpirit(declarer, codex::Kingdom::Fungi);
            continue;
        }
        if (session.getPhase() == codex::Phase::Observe) {
            bool started = false;
            for (char card = '1'; card <= '3' && !started; ++card) {
                started = session.handleKey(card, game, recorder).empty();
            }
            if (!started) break;
            continue;
        }
        if (session.handleKey(' ', game, recorder).empty()) continue;
        session.handleKey(session.getPhase() == codex::Phase::Place ? 'r' : 'R', game, recorder);
    }
    recorder.save(kLogPath);

    codex::Canvas canvas(100, 30);
    render(game, session, canvas);
    canvas.print(std::cout);
    std::cout << "log: " << recorder.getLines().size() << " actions in " << kLogPath << '\n';
    return 0;
}

int runReplay() {
    std::uint32_t seed = kSeed;
    std::vector<std::string> lines;
    std::vector<std::string> players;
    int level = static_cast<int>(codex::SoloLevel::Normal);
    if (!codex::loadActions(kLogPath, seed, lines, &players, &level)) {
        std::cout << "cannot read " << kLogPath << '\n';
        return 1;
    }

    auto builder = builderFor(seed);
    if (players.empty()) {
        builder.withSolo("player", static_cast<codex::SoloLevel>(level));
    } else {
        if (players.size() < 2 || players.size() > 4 ||
            !std::all_of(players.begin(), players.end(), codex::validPlayerName)) {
            throw std::runtime_error("invalid player list in replay.txt");
        }
        builder.withPlayers(players);
    }
    codex::Game game = builder.build();

    const std::string error = codex::applyActions(game, lines);
    if (!error.empty()) {
        std::cout << "replay failed: " << error << '\n';
        return 1;
    }
    if (game.getSpiritChooser() >= 0) {
        std::cout << "replay failed: missing spirit card color\n";
        return 1;
    }

    std::cout << "replayed " << lines.size() << " actions\n" << game << '\n';
    for (const std::string& winner : game.getWinners()) {
        std::cout << "winner " << winner << '\n';
    }
    return 0;
}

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

int runFrame(bool menu) {
    if (menu) {
        codex::Canvas canvas(72, 18);
        renderMenu(canvas);
        canvas.print(std::cout);
        return 0;
    }
    codex::Game game = builderFor(kSeed).withPlayers({"Alice", "Bob"}).build();
    while (game.getSecretChooser() >= 0) game.chooseSecretObjective(0);

    codex::Session session;
    session.beginTurn(game.getCurrentPlayerIndex());
    codex::Canvas canvas(100, 30);
    render(game, session, canvas);
    canvas.print(std::cout);
    return 0;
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

std::string textName(const codex::Card& card) {
    if (codex::isSpiritCard(card)) return "Spirit" + std::to_string(card.getId());
    std::string label;
    switch (card.getKind()) {
    case codex::CardKind::Starter: label = "S"; break;
    case codex::CardKind::Gold: label = "G"; break;
    case codex::CardKind::Resource: label = "R"; break;
    }
    return label + std::to_string(card.getId());
}

std::string textCell(const codex::PlacedCard& placed) {
    const codex::Card& card = *placed.getCard();
    std::string label;
    switch (card.getKind()) {
    case codex::CardKind::Starter: label = "S"; break;
    case codex::CardKind::Gold: label = "*"; break;
    case codex::CardKind::Resource: {
        static const char* const initials[] = {"F", "P", "A", "I"};
        label = card.getKingdom() ? initials[static_cast<int>(*card.getKingdom()) - 1] : "?";
        break;
    }
    }
    if (placed.getSide() == codex::Side::Back) {
        for (char& letter : label) {
            letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        }
    }
    return label;
}

void textBoard(std::ostream& out, const codex::Player& player, const std::vector<codex::Coordinate>& legal) {
    std::map<std::pair<int, int>, std::string> grid;
    int lowX = 0, highX = 0, lowY = 0, highY = 0;
    for (const codex::PlacedCard& placed : player.getBoard().getCards()) {
        const int x = placed.getPosition().getX();
        const int y = placed.getPosition().getY();
        grid[std::make_pair(x, y)] = textCell(placed);
        lowX = std::min(lowX, x); highX = std::max(highX, x);
        lowY = std::min(lowY, y); highY = std::max(highY, y);
    }
    for (const codex::Coordinate& cell : legal) {
        const int x = cell.getX();
        const int y = cell.getY();
        if (grid.count(std::make_pair(x, y)) == 0) grid[std::make_pair(x, y)] = ".";
        lowX = std::min(lowX, x); highX = std::max(highX, x);
        lowY = std::min(lowY, y); highY = std::max(highY, y);
    }
    out << "board (x right, y down; . legal, * gold, lowercase = back side)\n";
    out << "     ";
    for (int x = lowX; x <= highX; ++x) out << std::setw(3) << x;
    out << '\n';
    for (int y = lowY; y <= highY; ++y) {
        out << " y" << std::setw(3) << y << ' ';
        for (int x = lowX; x <= highX; ++x) {
            const auto found = grid.find(std::make_pair(x, y));
            out << ' ' << (found == grid.end() ? std::string(" ") : found->second);
        }
        out << '\n';
    }
}

void textStatus(std::ostream& out, const codex::Game& game, int handIndex) {
    const int seat = game.getCurrentPlayerIndex();
    const codex::Player& player = game.getPlayers().at(static_cast<std::size_t>(seat));
    out << "\nturn " << game.getTurnIndex() << " | seat " << seat << " (" << player.getName() << ") | "
        << (game.getTurnState() == codex::TurnState::Place ? "place a card" : "draw a card")
        << " | hand #" << (handIndex + 1) << '\n';
    for (const codex::Player& each : game.getPlayers()) {
        out << "  " << each.getName() << ": " << each.getScore() << " points, " << each.getHandSize()
            << " cards\n";
    }
    if (const codex::SoloOpponent* tybor = game.getSoloOpponent()) {
        out << "  tybor: " << tybor->getScore() << " points\n";
    }
    out << "  decks: resource " << game.getResourceDeck().getSize() << ", gold "
        << game.getGoldDeck().getSize() << '\n';
    out << "  centre:";
    const std::array<const codex::Card*, 4>& centre = game.getCentre();
    for (int slot = 0; slot < 4; ++slot) {
        if (centre[slot] == nullptr) out << " [" << (slot + 1) << "] empty";
        else out << " [" << (slot + 1) << "] " << textName(*centre[slot]) << ' ' << centre[slot]->getPoints() << "pt";
    }
    out << "\n  objectives:";
    for (const codex::Objective* objective : game.getCommonObjectives()) {
        out << ' ' << objective->getId() << ' ' << objective->getName() << ' '
            << objective->getPoints() << "pt |";
    }
    if (const codex::Objective* secret = player.getSecretObjective()) {
        out << " secret " << secret->getId() << ' ' << secret->getName() << ' ' << secret->getPoints() << "pt";
    }
    out << "\n  hand:\n";
    for (int index = 0; index < player.getHandSize(); ++index) {
        const codex::Card& card = *player.getHandCard(index);
        static const char* const names[] = {"TL", "TR", "BL", "BR"};
        out << "    [" << (index + 1) << "] " << textName(card) << " | " << card.getPoints() << "pt |";
        for (int corner = 0; corner < 4; ++corner) {
            out << ' ' << names[corner] << '='
                << codex::toString(card.getCorner(codex::Side::Front, static_cast<codex::CornerPosition>(corner)));
        }
        out << " || back:";
        for (int corner = 0; corner < 4; ++corner) {
            out << ' '
                << codex::toString(card.getCorner(codex::Side::Back, static_cast<codex::CornerPosition>(corner)));
        }
        out << '\n';
    }
    const std::vector<codex::Coordinate> legal =
        game.getLegalPlacements(seat, handIndex, codex::Side::Front);
    textBoard(out, player, legal);
}

void textHelp(std::ostream& out) {
    out << "commands: v view | 1-3 pick a hand card | f flip | p X Y place | d N draw N (1-6)\n"
           "          c N choose secret objective | h legal cells | ? help | q quit\n";
}

int runText(std::vector<std::string> names) {
    if (names.size() == 2) {
        const std::string& word = names[1];
        if (word == "easy") kSoloLevel = codex::SoloLevel::Easy;
        else if (word == "hard") kSoloLevel = codex::SoloLevel::Hard;
        else if (word != "normal") throw std::runtime_error("difficulty is easy, normal or hard");
        names.pop_back();
    }
    if (names.empty()) {
        std::cout << "number of players (1 = solo against Tybor, 2-4 hot seat): " << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) return 0;
        const int seats = toCount(line);
        if (seats < 1 || seats > 4) throw std::runtime_error("choose 1-4");
        for (int seat = 1; seat <= seats; ++seat) {
            const std::string label = "player " + std::to_string(seat);
            std::cout << label << " name [" << label << "]: " << std::flush;
            std::string value;
            if (!std::getline(std::cin, value)) return 0;
            names.push_back(value.empty() ? label : value);
        }
    }
    codex::GameBuilder builder = builderFor(kSeed);
    if (names.size() == 1) builder.withSolo(names.front(), kSoloLevel);
    else builder.withPlayers(names);
    codex::Game game = builder.build();

    int handIndex = 0;
    codex::Side side = codex::Side::Front;
    std::cout << "Codex Naturalis, text mode. Type ? for the commands.\n";
    for (;;) {
        if (game.isFinished()) {
            std::cout << "\nfinal scores:";
            for (const codex::Player& each : game.getPlayers()) {
                std::cout << ' ' << each.getName() << ' ' << each.getScore();
            }
            if (const codex::SoloOpponent* tybor = game.getSoloOpponent()) {
                std::cout << " | tybor " << tybor->getScore();
            }
            std::cout << "\nwinner:";
            for (const std::string& winner : game.getWinners()) std::cout << ' ' << winner;
            std::cout << '\n';
            return 0;
        }
        const int declarer = game.getSpiritChooser();
        if (declarer >= 0) {
            const codex::Player& player = game.getPlayers().at(static_cast<std::size_t>(declarer));
            std::cout << "\n" << player.getName()
                      << " spirit card: choose one kingdom for all your placed spirit cards"
                         ": 1 fungi, 2 plant, 3 animal, 4 insect\n> "
                      << std::flush;
            std::string answer;
            if (!std::getline(std::cin, answer)) return 0;
            const int pick = toCount(answer);
            if (pick >= 1 && pick <= 4) game.declareSpirit(static_cast<codex::Kingdom>(pick));
            else std::cout << "Choose 1-4.\n";
            continue;
        }
        const int chooser = game.getSecretChooser();
        if (chooser >= 0) {
            const codex::Player& player = game.getPlayers().at(static_cast<std::size_t>(chooser));
            std::cout << "\n" << player.getName() << " picks a secret objective:\n";
            const std::vector<const codex::Objective*>& options = player.getSecretOptions();
            for (std::size_t index = 0; index < options.size(); ++index) {
                std::cout << "  [" << (index + 1) << "] " << options[index]->getName() << ' '
                          << options[index]->getPoints() << "pt\n";
            }
            std::cout << "c N> " << std::flush;
        } else {
            textStatus(std::cout, game, handIndex);
            std::cout << "> " << std::flush;
        }
        std::string line;
        if (!std::getline(std::cin, line)) return 0;
        std::istringstream input(line);
        std::string command;
        input >> command;
        try {
            if (command.empty()) continue;
            if (command == "q" || command == "quit") return 0;
            if (command == "?" || command == "h" || command == "help") { textHelp(std::cout); continue; }
            if (command == "v" || command == "view") { textStatus(std::cout, game, handIndex); continue; }
            if (command == "f" || command == "flip") {
                side = side == codex::Side::Front ? codex::Side::Back : codex::Side::Front;
                std::cout << "side: " << (side == codex::Side::Front ? "front" : "back") << '\n';
                continue;
            }
            if (command == "p" || command == "place") {
                int x = 0, y = 0;
                if (!(input >> x >> y)) throw codex::Exception("usage: p X Y");
                game.playCard(game.getCurrentPlayerIndex(), handIndex, side, codex::Coordinate(x, y));
                side = codex::Side::Front;
                continue;
            }
            if (command == "d" || command == "draw") {
                int source = 0;
                if (!(input >> source) || source < 1 || source > 6) throw codex::Exception("usage: d N (1-6)");
                game.drawCard(game.getCurrentPlayerIndex(), static_cast<codex::DrawSource>(source - 1));
                handIndex = 0;
                continue;
            }
            if (command == "c" || command == "choose") {
                int option = 0;
                if (!(input >> option)) throw codex::Exception("usage: c N");
                game.chooseSecretObjective(option - 1);
                continue;
            }
            const int picked = toCount(command);
            if (picked >= 1 && picked <= 3) {
                if (picked > game.getPlayers().at(static_cast<std::size_t>(game.getCurrentPlayerIndex())).getHandSize()) {
                    throw codex::Exception("that hand card does not exist");
                }
                handIndex = picked - 1;
                continue;
            }
            textHelp(std::cout);
        } catch (const std::exception& error) {
            std::cout << "error: " << error.what() << '\n';
        }
    }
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

int runMain(int argc, char* argv[]) {
    try {
        const std::string_view mode = argc > 1 ? argv[1] : "";
        if (mode.empty()) return runMenu();
        if (mode == "glyphs") return runGlyphs();
        if (mode == "dump") return runDump();
        if (mode == "replay") return runReplay();
        if (mode == "frame") return runFrame(argc > 2 && std::string_view(argv[2]) == "menu");
        if (mode == "text") {
            std::vector<std::string> words;
            for (int index = 2; index < argc; ++index) words.push_back(argv[index]);
            return runText(words);
        }
        if (mode == "solo") return runLocal({"player"});
        if (mode == "multi") {
            const int seats = argc == 3 ? toCount(argv[2]) : 2;
            if (argc > 3 || seats < 2) throw std::runtime_error("choose 2, 3 or 4 seats");
            std::vector<std::string> names;
            for (int seat = 1; seat <= seats; ++seat) names.push_back("player " + std::to_string(seat));
            return runLocal(names);
        }
        if (mode == "host" && (argc == 4 || argc == 5)) {
            return runHost(toCount(argv[2]), argv[3], toPort(argc == 5 ? argv[4] : ""));
        }
        if (mode == "join" && (argc == 4 || argc == 5)) {
            return codex::joinLan(argv[2], toPort(argc == 5 ? argv[4] : ""), argv[3]);
        }
        std::cerr << "Usage: codex [text NAME|solo|multi [SEATS]|host SEATS NAME [PORT]|join IPv4 NAME [PORT]"
                     "|dump|replay|frame [menu]|glyphs]\n";
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "Codex Naturalis: " << error.what() << '\n';
        return 1;
    }
}

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
    std::vector<std::string> arguments;
    arguments.reserve(argc);
    for (int index = 0; index < argc; ++index) {
        const int size = WideCharToMultiByte(CP_UTF8, 0, argv[index], -1, nullptr, 0, nullptr, nullptr);
        if (size < 1) return 1;
        std::string argument(static_cast<std::size_t>(size), '\0');
        WideCharToMultiByte(CP_UTF8, 0, argv[index], -1, argument.data(), size, nullptr, nullptr);
        argument.pop_back();
        arguments.push_back(std::move(argument));
    }
    std::vector<char*> pointers;
    for (auto& argument : arguments) pointers.push_back(argument.data());
    return runMain(argc, pointers.data());
}
#else
int main(int argc, char* argv[]) { return runMain(argc, argv); }
#endif
