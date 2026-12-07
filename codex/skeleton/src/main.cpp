#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>

#include "control.hpp"
#include "library.hpp"
#include "record.hpp"
#include "view.hpp"

namespace {

constexpr std::uint32_t kSeed = 42u;
constexpr const char* kLogPath = "replay.txt";
// Below this the regions would overlap, so the window is asked to grow instead.
constexpr int kMinColumns = 100;
constexpr int kMinRows = 30;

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

// Plays a whole game through the input layer, saves the log and prints the last
// frame. The policy is flat, but every key still goes through Session, so this
// covers placement, drawing, Tybor's turns and the end of the game at once.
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

// Rebuilds a game from a log and prints the result.
int runReplay() {
    std::uint32_t seed = kSeed;
    std::vector<std::string> lines;
    if (!codex::loadActions(kLogPath, seed, lines)) {
        std::cout << "cannot read " << kLogPath << '\n';
        return 1;
    }

    codex::Game game = codex::GameBuilder(
                            codex::CardLibrary::getInstance().getCards(),
                            codex::CardLibrary::getInstance().getObjectives(), seed)
                            .withSolo("player")
                            .build();

    const std::string error = codex::applyActions(game, lines);
    if (!error.empty()) {
        std::cout << "replay failed: " << error << '\n';
        return 1;
    }

    std::cout << "replayed " << lines.size() << " actions\n" << game << '\n';
    for (const std::string& winner : game.getWinners()) {
        std::cout << "winner " << winner << '\n';
    }
    return 0;
}

}   // namespace

namespace {

// What the start menu decided: a solo game against the automa, or a hot seat game for
// two to four players sharing one keyboard.
struct Setup {
    bool solo = false;
    std::vector<std::string> names;
};

int toCount(const std::string& line) {
    if (line.size() != 1 || line[0] < '1' || line[0] > '4') return 0;
    return line[0] - '0';
}

Setup askSetup() {
    std::cout << "codex naturalis\n\n"
                 " 1  solo    you against tybor\n"
                 " 2  two players, one keyboard\n"
                 " 3  three players, one keyboard\n"
                 " 4  four players, one keyboard\n\n"
                 "number of players: "
              << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) return {};
    const int count = toCount(line);
    if (count == 0) {
        std::cout << "please type 1, 2, 3 or 4\n";
        return {};
    }

    Setup setup;
    setup.solo = count == 1;
    for (int index = 1; index <= count; ++index) {
        std::cout << "name of player " << index << " (default player " << index << "): "
                  << std::flush;
        std::string name;
        if (!std::getline(std::cin, name)) return {};
        if (name.empty()) name = "player " + std::to_string(index);
        setup.names.push_back(name);
    }
    return setup;
}

}   // namespace

// One frame to standard output: enough to check a layout change or to take a
// screenshot for the report without a live terminal.
int runFrame() {
    const std::vector<std::unique_ptr<codex::Card>>& cards =
        codex::CardLibrary::getInstance().getCards();
    const std::vector<codex::Objective>& objectives =
        codex::CardLibrary::getInstance().getObjectives();

    codex::GameBuilder builder(cards, objectives, kSeed);
    builder.withPlayers({"Alice", "Bob"});
    codex::Game game = builder.build();
    while (game.getSecretChooser() >= 0) game.chooseSecretObjective(0);

    codex::Session session;
    session.beginTurn(game.getCurrentPlayerIndex());
    codex::Canvas canvas(100, 30);
    render(game, session, canvas);
    canvas.print(std::cout);
    return 0;
}

int main(int argc, char* argv[]) {
    const std::string mode = argc > 1 ? argv[1] : "";

    if (mode == "glyphs") return runGlyphs();
    if (mode == "dump") return runDump();
    if (mode == "replay") return runReplay();
    if (mode == "frame") return runFrame();

    const std::vector<std::unique_ptr<codex::Card>>& cards =
        codex::CardLibrary::getInstance().getCards();
    const std::vector<codex::Objective>& objectives =
        codex::CardLibrary::getInstance().getObjectives();

    // The menu is asked before the terminal takes the console over: raw key reading and
    // line input do not mix, and a name needs a whole line.
    codex::GameBuilder builder(cards, objectives, kSeed);
    if (mode == "solo") {
        builder.withSolo("player");
    } else if (mode == "multi") {
        builder.withPlayers({"player 1", "player 2"});
    } else {
        const Setup setup = askSetup();
        if (setup.names.empty()) return 0;
        if (setup.solo) {
            builder.withSolo(setup.names.front());
        } else {
            builder.withPlayers(setup.names);
        }
    }
    codex::Game game = builder.build();

    codex::Terminal terminal;
    while (terminal.getColumns() < kMinColumns || terminal.getRows() < kMinRows) {
        std::cout << "\x1b[2J\x1b[H"
                  << "enlarge the window to at least " << kMinColumns << 'x' << kMinRows
                  << " (now " << terminal.getColumns() << 'x' << terminal.getRows()
                  << "), any key to retry, Q to quit\r"
                  << std::flush;
        if (terminal.readKey() == 'Q') return 0;
    }

    codex::Session session;
    session.beginTurn(game.getCurrentPlayerIndex());
    codex::Recorder recorder(kSeed);

    codex::Canvas canvas(terminal.getColumns(), terminal.getRows());
    std::string message = "arrows look around   1-3 play   r flip   space confirm   Q quit";

    while (true) {
        // The window can be resized between two frames; the layout is cheap enough
        // to rebuild every time, and it is the only thing that knows the size.
        canvas.resize(std::max(terminal.getColumns(), kMinColumns),
                      std::max(terminal.getRows(), kMinRows));
        const codex::Layout layout(canvas.getColumns(), canvas.getRows());
        render(game, session, canvas);

        std::string hint = message;
        if (game.getSecretChooser() >= 0) {
            hint = "1 / 2 keep one secret objective     Q quit";
        } else if (game.isFinished()) {
            hint = "game over     Q quit";
        }
        canvas.put(0, layout.getMessageRow(), hint, codex::Color::White);
        terminal.draw(canvas);

        const char key = terminal.readKey();
        if (key == 'Q') break;
        if (game.isFinished()) continue;

        const std::string result = session.handleKey(key, game, recorder);
        if (!result.empty()) message = result;
    }

    recorder.save(kLogPath);
    std::cout << "\x1b[2J\x1b[H";
    for (const std::string& winner : game.getWinners()) {
        std::cout << "winner " << winner << '\n';
    }
    return 0;
}
