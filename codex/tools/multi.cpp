#include "data.hpp"
#include "model.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace codex;

namespace {

DrawSource firstSource(const Game& game) {
    const std::array<const Card*, 4>& centre = game.getCentre();
    for (int slot = 0; slot < 4; ++slot) {
        if (centre[static_cast<std::size_t>(slot)] != nullptr) {
            return static_cast<DrawSource>(slot);
        }
    }
    if (!game.getResourceDeck().isEmpty()) return DrawSource::ResourceDeck;
    return DrawSource::GoldDeck;
}

} // namespace

int main(int argc, char** argv) {
    // The rules allow one to four players; a test tool should not invent a fifth.
    const int players = std::min(4, std::max(2, argc > 1 ? std::atoi(argv[1]) : 2));
    const int games = argc > 2 ? std::atoi(argv[2]) : 10;
    std::vector<std::string> names;
    for (int i = 0; i < players; ++i) names.push_back("p" + std::to_string(i));

    for (int seed = 1; seed <= games; ++seed) {
        Game game = GameBuilder(data::cards(), data::objectives(),
                                static_cast<std::uint32_t>(seed))
                        .withPlayers(names)
                        .build();
        while (game.getSecretChooser() >= 0) game.chooseSecretObjective(0);

        int steps = 0;
        while (!game.isFinished() && steps < 4000) {
            const int player = game.getCurrentPlayerIndex();
            if (game.getTurnState() == TurnState::Place) {
                bool placed = false;
                for (int hand = 0; hand < game.getPlayers()[static_cast<std::size_t>(player)]
                                             .getHandSize() &&
                                   !placed;
                     ++hand) {
                    for (int side = 0; side < 2 && !placed; ++side) {
                        const Side face = side == 0 ? Side::Front : Side::Back;
                        const std::vector<Coordinate> cells =
                            game.getLegalPlacements(player, hand, face);
                        if (cells.empty()) continue;
                        try {
                            game.playCard(player, hand, face, cells.front());
                            placed = true;
                        } catch (const Exception&) {
                        }
                    }
                }
                if (!placed) break;
            } else {
                try {
                    game.drawCard(player, firstSource(game));
                } catch (const Exception&) {
                    break;
                }
            }
            ++steps;
        }

        std::printf("seed %d  finished %d  turn %d  ", seed, game.isFinished() ? 1 : 0,
                    game.getTurnIndex());
        for (const Player& player : game.getPlayers()) {
            std::printf("%s %dpt(%d cards)  ", player.getName().c_str(), player.getScore(),
                        static_cast<int>(player.getBoard().getCards().size()));
        }
        const std::vector<std::string> winners = game.getWinners();
        std::printf("winners:");
        for (const std::string& name : winners) std::printf(" %s", name.c_str());
        std::printf("\n");
    }
    return 0;
}
