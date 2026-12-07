#include "model.hpp"

#include <algorithm>
#include <map>
#include <numeric>
#include <ostream>
#include <random>
#include <string>
#include <utility>

namespace codex {

namespace {

constexpr std::array<std::string_view, 3> kKindNames = {"resource", "gold", "starter"};
constexpr std::array<std::string_view, 5> kScoringNames = {
    "fixed", "per-corner", "per-feather", "per-potion", "per-scroll",
};

void shuffleIndices(std::vector<std::size_t>& order, std::uint32_t seed) {
    std::mt19937 rng(seed);
    for (std::size_t i = order.size(); i > 1; --i) {
        std::swap(order[i - 1], order[rng() % i]);
    }
}

}   // namespace

// card

Card::Card(int id, std::array<std::array<Symbol, 4>, 2> corners, int points)
    : id(id), corners(std::move(corners)), points(points) {}

int Card::getId() const { return id; }

int Card::getPoints() const { return points; }

Symbol Card::getCorner(Side s, CornerPosition p) const {
    return corners[static_cast<std::size_t>(s)][static_cast<std::size_t>(p)];
}

bool Card::canPay(const SymbolCounts&) const { return true; }

// A card placed face up is worth what its banner prints; twelve resource cards
// carry 1, the rest carry 0, and gold cards override this to add their own rule.
int Card::placeScore(int, const SymbolCounts&) const { return points; }

void Card::print(std::ostream& out) const {
    out << '#' << id << ' ' << kKindNames[static_cast<std::size_t>(getKind())];
    const std::optional<Kingdom> kingdom = getKingdom();
    out << ' ' << (kingdom ? toString(*kingdom) : "none");
    out << ' ' << points << "pt";
}

ResourceCard::ResourceCard(int id, Kingdom kingdom,
                           std::array<std::array<Symbol, 4>, 2> corners, int points)
    : Card(id, std::move(corners), points), kingdom(kingdom) {}

CardKind ResourceCard::getKind() const { return CardKind::Resource; }

std::optional<Kingdom> ResourceCard::getKingdom() const { return kingdom; }

std::vector<Symbol> ResourceCard::getPermanent(Side s) const {
    if (s == Side::Front) return {};
    return {symbolOf(kingdom)};
}

StarterCard::StarterCard(int id, std::array<std::array<Symbol, 4>, 2> corners,
                         std::vector<Symbol> frontPermanent)
    : Card(id, std::move(corners), 0), frontPermanent(std::move(frontPermanent)) {}

CardKind StarterCard::getKind() const { return CardKind::Starter; }

std::optional<Kingdom> StarterCard::getKingdom() const { return std::nullopt; }

std::vector<Symbol> StarterCard::getPermanent(Side s) const {
    if (s == Side::Back) return {};
    return frontPermanent;
}

GoldCard::GoldCard(int id, Kingdom kingdom,
                   std::array<std::array<Symbol, 4>, 2> corners, int points,
                   SymbolCounts cost, GoldScoring scoring)
    : Card(id, std::move(corners), points),
      kingdom(kingdom),
      cost(std::move(cost)),
      scoring(scoring) {}

CardKind GoldCard::getKind() const { return CardKind::Gold; }

std::optional<Kingdom> GoldCard::getKingdom() const { return kingdom; }

std::vector<Symbol> GoldCard::getPermanent(Side s) const {
    if (s == Side::Front) return {};
    return {symbolOf(kingdom)};
}

const SymbolCounts& GoldCard::getCost() const { return cost; }

GoldScoring GoldCard::getScoring() const { return scoring; }

bool GoldCard::canPay(const SymbolCounts& visibleBefore) const {
    return visibleBefore.contains(cost);
}

int GoldCard::placeScore(int coveredCorners, const SymbolCounts& visibleAfter) const {
    if (scoring == GoldScoring::Fixed) {
        return getPoints();
    }
    if (scoring == GoldScoring::PerCoveredCorner) {
        return getPoints() * coveredCorners;
    }
    // The three object variants follow Object in the same order, offset by 3.
    const Symbol target = static_cast<Symbol>(static_cast<int>(scoring) + 3);
    return getPoints() * visibleAfter.getCount(target);
}

void GoldCard::print(std::ostream& out) const {
    Card::print(out);
    out << " cost[" << cost << "] "
        << kScoringNames[static_cast<std::size_t>(scoring)];
}

// objective

Objective::Objective(int id, std::string name, int points)
    : id(id), name(std::move(name)), points(points) {}

// The sixteen objective cards, each bound to its rule by id. Nothing else reads the
// card data, so a change here is a change to the rule and to nothing else.
ObjectiveShape shapeOf(const Objective& objective) {
    switch (objective.getId()) {
        case 87: return {ObjectiveKind::Diagonal, Symbol::Fungi, Symbol::None, Direction::BottomLeftToTopRight};
        case 88: return {ObjectiveKind::Diagonal, Symbol::Plant, Symbol::None, Direction::TopLeftToBottomRight};
        case 89: return {ObjectiveKind::Diagonal, Symbol::Animal, Symbol::None, Direction::BottomLeftToTopRight};
        case 90: return {ObjectiveKind::Diagonal, Symbol::Insect, Symbol::None, Direction::TopLeftToBottomRight};
        case 91: return {ObjectiveKind::Elbow, Symbol::Fungi, Symbol::Plant, Direction::BottomRightCorner};
        case 92: return {ObjectiveKind::Elbow, Symbol::Plant, Symbol::Insect, Direction::BottomLeftCorner};
        case 93: return {ObjectiveKind::Elbow, Symbol::Animal, Symbol::Fungi, Direction::TopRightCorner};
        case 94: return {ObjectiveKind::Elbow, Symbol::Insect, Symbol::Animal, Direction::TopLeftCorner};
        case 95: return {ObjectiveKind::KingdomTriples, Symbol::Fungi, Symbol::None, Direction::None};
        case 96: return {ObjectiveKind::KingdomTriples, Symbol::Plant, Symbol::None, Direction::None};
        case 97: return {ObjectiveKind::KingdomTriples, Symbol::Animal, Symbol::None, Direction::None};
        case 98: return {ObjectiveKind::KingdomTriples, Symbol::Insect, Symbol::None, Direction::None};
        case 99: return {ObjectiveKind::ObjectSet, Symbol::None, Symbol::None, Direction::None};
        case 100: return {ObjectiveKind::ObjectPairs, Symbol::Scroll, Symbol::None, Direction::None};
        case 101: return {ObjectiveKind::ObjectPairs, Symbol::Potion, Symbol::None, Direction::None};
        case 102: return {ObjectiveKind::ObjectPairs, Symbol::Feather, Symbol::None, Direction::None};
        default: throw Exception("unknown objective id " + std::to_string(objective.getId()));
    }
}

int Objective::getId() const { return id; }

const std::string& Objective::getName() const { return name; }

int Objective::getPoints() const { return points; }









void Objective::print(std::ostream& out) const {
    out << '#' << id << " \"" << name << "\" " << points << "pt";
}

// deck

Deck::Deck() = default;

Deck::Deck(std::vector<const Card*> cards, std::uint32_t seed)
    : cards(std::move(cards)) {
    // mt19937 output is fully specified by the standard, so the order is the same
    // on every compiler. std::shuffle would not be.
    std::mt19937 rng(seed);
    for (std::size_t i = this->cards.size(); i > 1; --i) {
        std::swap(this->cards[i - 1], this->cards[rng() % i]);
    }
}

std::optional<const Card*> Deck::draw() {
    if (cards.empty()) return std::nullopt;
    const Card* top = cards.back();
    cards.pop_back();
    return top;
}

bool Deck::isEmpty() const { return cards.empty(); }

int Deck::getSize() const { return static_cast<int>(cards.size()); }

const Card* Deck::takeKingdom(Kingdom kingdom) {
    for (auto it = cards.begin(); it != cards.end(); ++it) {
        const std::optional<Kingdom> card = (*it)->getKingdom();
        if (card && *card == kingdom) {
            const Card* taken = *it;
            cards.erase(it);
            return taken;
        }
    }
    return nullptr;
}

void Deck::print(std::ostream& out) const {
    out << "deck[" << cards.size() << ']';
    for (std::size_t i = 0; i < 3 && i < cards.size(); ++i) {
        out << ' ' << cards[cards.size() - 1 - i]->getId();
    }
}

// placement

PlacedCard::PlacedCard(Coordinate position, const Card* card, Side side)
    : position(position), card(card), side(side), covered{} {}

Coordinate PlacedCard::getPosition() const { return position; }

const Card* PlacedCard::getCard() const { return card; }

Side PlacedCard::getSide() const { return side; }

bool PlacedCard::isCovered(CornerPosition p) const {
    return covered[static_cast<std::size_t>(p)];
}

void PlacedCard::markCovered(CornerPosition p) {
    covered[static_cast<std::size_t>(p)] = true;
}

void PlacedCard::print(std::ostream& out) const {
    out << position << ' ';
    if (card != nullptr) out << *card;
    out << ' ' << (side == Side::Front ? "front" : "back") << " covered[";
    for (int i = 0; i < 4; ++i) {
        if (covered[static_cast<std::size_t>(i)]) out << ' ' << i;
    }
    out << " ]";
}

// board

Board::Board(const Card& starter, Side side) {
    cards.emplace_back(Coordinate{0, 0}, &starter, side);
    visible = symbolsOf(starter, side);
    addAnchoredNeighbours(cards.back());
}

const PlacedCard* Board::getPlacedCard(Coordinate c) const {
    for (const PlacedCard& placed : cards) {
        if (placed.getPosition() == c) return &placed;
    }
    return nullptr;
}

bool Board::isOccupied(Coordinate c) const { return getPlacedCard(c) != nullptr; }

int Board::getCoveredCount(Coordinate c) const {
    int count = 0;
    for (int d = 0; d < 4; ++d) {
        const CornerPosition p = static_cast<CornerPosition>(d);
        const PlacedCard* neighbour = getPlacedCard(c + offsetOf(p));
        if (neighbour != nullptr
            && neighbour->getCard()->getCorner(neighbour->getSide(), opposite(p)) != Symbol::Hidden) {
            ++count;
        }
    }
    return count;
}

bool Board::canPlace(const Card& card, Side side, Coordinate c) const {
    if (getCoveredCount(c) == 0) return false;
    if (isOccupied(c)) return false;
    if (side == Side::Front && !card.canPay(visible)) return false;
    return true;
}

std::vector<Coordinate> Board::getLegalPlacements(const Card& card, Side side) const {
    std::vector<Coordinate> out;
    // The requirement does not depend on the cell, so it is checked once.
    if (side == Side::Front && !card.canPay(visible)) return out;
    out.assign(frontier.begin(), frontier.end());
    return out;
}

const SymbolCounts& Board::getVisibleSymbols() const { return visible; }

const std::vector<PlacedCard>& Board::getCards() const { return cards; }

const std::set<Coordinate, CoordinateLess>& Board::getFrontier() const { return frontier; }

int Board::place(const Card& card, Side side, Coordinate c) {
    const int covered = getCoveredCount(c);

    // Covered neighbours are handled by index: appending below may reallocate.
    for (std::size_t i = 0; i < cards.size(); ++i) {
        PlacedCard& neighbour = cards[i];
        for (int d = 0; d < 4; ++d) {
            const CornerPosition p = static_cast<CornerPosition>(d);
            if (!(neighbour.getPosition() == c + offsetOf(p))) continue;
            const CornerPosition facing = opposite(p);
            neighbour.markCovered(facing);
            visible.add(neighbour.getCard()->getCorner(neighbour.getSide(), facing), -1);
        }
    }

    frontier.erase(c);
    cards.emplace_back(c, &card, side);
    for (int d = 0; d < 4; ++d) {
        visible.add(card.getCorner(side, static_cast<CornerPosition>(d)));
    }
    for (Symbol s : card.getPermanent(side)) {
        visible.add(s);
    }
    addAnchoredNeighbours(cards.back());
    return covered;
}

void Board::addAnchoredNeighbours(const PlacedCard& placed) {
    for (int d = 0; d < 4; ++d) {
        const CornerPosition p = static_cast<CornerPosition>(d);
        if (placed.getCard()->getCorner(placed.getSide(), p) == Symbol::Hidden) continue;
        const Coordinate target = placed.getPosition() + offsetOf(p);
        if (!isOccupied(target)) frontier.insert(target);
    }
}

void Board::print(std::ostream& out) const {
    out << "board[" << cards.size() << "] frontier[" << frontier.size()
        << "] visible: " << visible;
}

// spirit card

SpiritCard::SpiritCard(const Card& inner, Symbol spirit)
    : Card(inner.getId(),
           {{{inner.getCorner(Side::Front, CornerPosition::TopLeft),
              inner.getCorner(Side::Front, CornerPosition::TopRight),
              inner.getCorner(Side::Front, CornerPosition::BottomLeft),
              inner.getCorner(Side::Front, CornerPosition::BottomRight)},
             {inner.getCorner(Side::Back, CornerPosition::TopLeft),
              inner.getCorner(Side::Back, CornerPosition::TopRight),
              inner.getCorner(Side::Back, CornerPosition::BottomLeft),
              inner.getCorner(Side::Back, CornerPosition::BottomRight)}}},
           inner.getPoints()),
      inner(inner),
      spirit(spirit) {}

CardKind SpiritCard::getKind() const { return inner.getKind(); }

std::optional<Kingdom> SpiritCard::getKingdom() const { return inner.getKingdom(); }

std::vector<Symbol> SpiritCard::getPermanent(Side s) const {
    std::vector<Symbol> symbols = inner.getPermanent(s);
    symbols.push_back(spirit);
    return symbols;
}

bool SpiritCard::canPay(const SymbolCounts& visibleBefore) const {
    return inner.canPay(visibleBefore);
}

int SpiritCard::placeScore(int coveredCorners, const SymbolCounts& visibleAfter) const {
    return inner.placeScore(coveredCorners, visibleAfter);
}

const Card& SpiritCard::getInner() const { return inner; }

Symbol SpiritCard::getSpirit() const { return spirit; }

const Card* empower(const Card& card, Symbol spirit) {
    if (spirit == Symbol::None) return &card;
    // One decorated card per pair, kept for the life of the process: the deck, the
    // hands and the board can then go on storing plain pointers, and copying a Game
    // stays a copy of pointers.
    static std::map<std::pair<int, int>, std::unique_ptr<Card>> cache;
    const std::pair<int, int> key(card.getId(), static_cast<int>(spirit));
    auto found = cache.find(key);
    if (found == cache.end()) {
        found = cache.emplace(key, std::make_unique<SpiritCard>(card, spirit)).first;
    }
    return found->second.get();
}

// objectives

Coordinate lineStep(Direction direction) {
    switch (direction) {
        case Direction::BottomLeftToTopRight: return {1, -1};
        case Direction::TopLeftToBottomRight: return {1, 1};
        default: return {0, 0};
    }
}

Coordinate elbowArms(Direction direction) {
    switch (direction) {
        case Direction::BottomRightCorner:
        case Direction::TopRightCorner: return {-1, 0};
        case Direction::BottomLeftCorner:
        case Direction::TopLeftCorner: return {1, 0};
        default: return {0, 0};
    }
}

namespace {

// A symbol counts once for every visible corner and every printed resource.
int visibleCount(const Board& board, Symbol symbol) {
    return board.getVisibleSymbols().getCount(symbol);
}

// Every three cards of one kingdom in a straight line along the objective's own
// direction count as a pattern; the opposite diagonal does not count.
int diagonalScore(const Objective& objective, const Board& board) {
    const ObjectiveShape shape = shapeOf(objective);
    const Symbol kingdom = shape.first;
    const Coordinate step = lineStep(shape.direction);
    const Coordinate back{-step.getX(), -step.getY()};
    int triples = 0;
    for (const PlacedCard& placed : board.getCards()) {
        if (kingdomOf(*placed.getCard()) != kingdom) continue;
        const PlacedCard* before = board.getPlacedCard(placed.getPosition() + back);
        if (before != nullptr && kingdomOf(*before->getCard()) == kingdom) continue;
        triples += (1 + runLength(board, placed.getPosition(), step, kingdom)) / 3;
    }
    return triples * objective.getPoints();
}

// Three cards forming an elbow: the single card is `second`, and the two cards of
// `first` sit one above the other on the side the objective names. A card belongs
// to at most one pattern, so the score is the largest set of pairwise disjoint
// elbows.
void packElbows(const std::vector<std::array<Coordinate, 3>>& elbows, std::size_t index,
                const std::vector<Coordinate>& used, int chosen, int& best) {
    if (chosen + static_cast<int>(elbows.size() - index) <= best) return;
    if (index == elbows.size()) {
        best = chosen;
        return;
    }

    const std::array<Coordinate, 3>& elbow = elbows[index];
    const bool free = std::none_of(elbow.begin(), elbow.end(), [&used](Coordinate cell) {
        return std::find(used.begin(), used.end(), cell) != used.end();
    });
    if (free) {
        std::vector<Coordinate> next = used;
        next.insert(next.end(), elbow.begin(), elbow.end());
        packElbows(elbows, index + 1, next, chosen + 1, best);
    }
    packElbows(elbows, index + 1, used, chosen, best);
}

int elbowScore(const Objective& objective, const Board& board) {
    const ObjectiveShape shape = shapeOf(objective);
    const Symbol pair = shape.first;
    const Symbol single = shape.second;
    const Coordinate column{elbowArms(shape.direction).getX(), 0};

    std::vector<std::array<Coordinate, 3>> elbows;
    for (const PlacedCard& card : board.getCards()) {
        if (kingdomOf(*card.getCard()) != single) continue;

        const PlacedCard* above = board.getPlacedCard(card.getPosition() + column + Coordinate{0, -1});
        const PlacedCard* below = board.getPlacedCard(card.getPosition() + column + Coordinate{0, 1});
        if (above == nullptr || below == nullptr) continue;
        if (kingdomOf(*above->getCard()) != pair || kingdomOf(*below->getCard()) != pair) continue;
        elbows.push_back({card.getPosition(), above->getPosition(), below->getPosition()});
    }

    int best = 0;
    packElbows(elbows, 0, {}, 0, best);
    return best * objective.getPoints();
}

}   // namespace

Symbol kingdomOf(const Card& card) {
    const std::optional<Kingdom> kingdom = card.getKingdom();
    return kingdom ? symbolOf(*kingdom) : Symbol::None;
}

int runLength(const Board& board, Coordinate cell, Coordinate step, Symbol kingdom) {
    int length = 0;
    Coordinate at = cell + step;
    while (true) {
        const PlacedCard* placed = board.getPlacedCard(at);
        if (placed == nullptr) break;
        if (kingdomOf(*placed->getCard()) != kingdom) break;
        ++length;
        at = at + step;
    }
    return length;
}

int objectiveSum(const Board& board, const std::vector<const Objective*>& objectives) {
    int total = 0;
    for (const Objective* objective : objectives) {
        if (objective != nullptr) total += scoreObjective(*objective, board);
    }
    return total;
}

int playerObjectiveScore(const Game& game, int playerIndex) {
    const Player& player = game.getPlayers()[static_cast<std::size_t>(playerIndex)];
    std::vector<const Objective*> objectives = game.getCommonObjectives();
    if (player.getSecretObjective() != nullptr) {
        objectives.push_back(player.getSecretObjective());
    }
    return objectiveSum(player.getBoard(), objectives);
}

int scoreObjective(const Objective& objective, const Board& board) {
    const ObjectiveShape shape = shapeOf(objective);
    const int points = objective.getPoints();
    switch (shape.kind) {
        case ObjectiveKind::Diagonal:
            return diagonalScore(objective, board);
        case ObjectiveKind::Elbow:
            return elbowScore(objective, board);
        case ObjectiveKind::KingdomTriples:
            return visibleCount(board, shape.first) / 3 * points;
        case ObjectiveKind::ObjectSet:
            return std::min({visibleCount(board, Symbol::Feather),
                             visibleCount(board, Symbol::Potion),
                             visibleCount(board, Symbol::Scroll)})
                 * points;
        case ObjectiveKind::ObjectPairs:
            return visibleCount(board, shape.first) / 2 * points;
    }
    return 0;
}

// rules on cards

SymbolCounts symbolsOf(const Card& card, Side side) {
    SymbolCounts out;
    for (int i = 0; i < 4; ++i) {
        out.add(card.getCorner(side, static_cast<CornerPosition>(i)));
    }
    for (Symbol s : card.getPermanent(side)) {
        out.add(s);
    }
    return out;
}

// player

Player::Player(std::string name, const Card& starter, Side starterSide, Symbol spirit)
    : name(std::move(name)),
      board(starter, starterSide),
      secretOptions{},
      secretObjective(nullptr),
      score(0),
      spirit(spirit),
      spiritUsed(false) {}

const std::string& Player::getName() const { return name; }

Board& Player::getBoard() { return board; }

const Board& Player::getBoard() const { return board; }

int Player::getHandSize() const { return static_cast<int>(hand.size()); }

const Card* Player::getHandCard(int index) const {
    return hand[static_cast<std::size_t>(index)];
}

const std::vector<const Card*>& Player::getHand() const { return hand; }

void Player::addToHand(const Card* card) { hand.push_back(card); }

const Card* Player::takeFromHand(int index) {
    const Card* card = hand[static_cast<std::size_t>(index)];
    hand.erase(hand.begin() + index);
    return card;
}

void Player::setSecretOptions(std::vector<const Objective*> options) {
    secretOptions = std::move(options);
}

const std::vector<const Objective*>& Player::getSecretOptions() const { return secretOptions; }

void Player::chooseSecretObjective(int index) {
    secretObjective = secretOptions[static_cast<std::size_t>(index)];
}

const Objective* Player::getSecretObjective() const { return secretObjective; }

int Player::getScore() const { return score; }

void Player::addScore(int points) { score += points; }

Symbol Player::getSpirit() const { return spirit; }

bool Player::hasSpirit() const { return spirit != Symbol::None && !spiritUsed; }

void Player::spendSpirit() { spiritUsed = true; }

void Player::empowerInHand(int index, Symbol symbol) {
    if (index < 0 || index >= static_cast<int>(hand.size())) {
        throw Exception("no card at hand position " + std::to_string(index));
    }
    hand[static_cast<std::size_t>(index)] = empower(*hand[static_cast<std::size_t>(index)], symbol);
}

void Player::print(std::ostream& out) const {
    out << name << ' ' << score << "pt hand[" << hand.size() << "] " << board;
}

// solo

SoloOpponent::SoloOpponent() : resources{}, score(0) {}

int SoloOpponent::getScore() const { return score; }

int SoloOpponent::getResourceCount(Kingdom kingdom) const {
    return resources.getKingdomCount(kingdom);
}

bool SoloOpponent::canPay(const Card& card) const { return card.canPay(resources); }

void SoloOpponent::takeResource(Symbol kingdom) { resources.add(kingdom); }

void SoloOpponent::addScore(int points) { score += points; }

// game

Game::Game()
    : mode(GameMode::Multi),
      solo(std::nullopt),
      centre{},
      commonObjectives{},
      turnIndex(0),
      lastTurnIndex(-1),
      turnState(TurnState::Place),
      finished(false) {}

GameBuilder::GameBuilder(const std::vector<std::unique_ptr<Card>>& cards,
                         const std::vector<Objective>& objectives,
                         std::uint32_t seed)
    : cards(cards), objectives(objectives), seed(seed), solo(false) {}

GameBuilder& GameBuilder::withPlayers(std::vector<std::string> playerNames) {
    names = std::move(playerNames);
    solo = false;
    return *this;
}

GameBuilder& GameBuilder::withSolo(std::string name) {
    this->names = {std::move(name)};
    solo = true;
    return *this;
}

void GameBuilder::sortCards(std::vector<const Card*>& starters,
                            std::vector<const Card*>& resources,
                            std::vector<const Card*>& golds) const {
    for (const std::unique_ptr<Card>& card : cards) {
        switch (card->getKind()) {
            case CardKind::Starter:  starters.push_back(card.get()); break;
            case CardKind::Resource: resources.push_back(card.get()); break;
            case CardKind::Gold:     golds.push_back(card.get()); break;
        }
    }
}

Game GameBuilder::build() const {
    std::vector<const Card*> starters, resources, golds;
    sortCards(starters, resources, golds);

    Game game;
    game.mode = solo ? GameMode::Solo : GameMode::Multi;
    game.resourceDeck = Deck(resources, seed);
    game.goldDeck = Deck(golds, seed * 2654435761u + 1u);

    // The objectives are dealt from one shuffled order, so the two common ones and
    // the private pairs can never overlap.
    std::vector<std::size_t> order(objectives.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    shuffleIndices(order, seed * 2246822519u + 1u);

    // One spirit each, dealt from the seven symbol classes, so two players rarely
    // hold the same one and the choice is worth thinking about.
    std::vector<std::size_t> spirits(7);
    std::iota(spirits.begin(), spirits.end(), std::size_t{1});
    shuffleIndices(spirits, seed * 1103515245u + 7u);

    for (std::size_t i = 0; i < names.size(); ++i) {
        game.players.emplace_back(names[i], *starters[i], Side::Front,
                                  static_cast<Symbol>(spirits[i % spirits.size()]));
    }
    for (Player& player : game.players) {
        for (int k = 0; k < 2; ++k) {
            player.addToHand(game.resourceDeck.draw().value_or(nullptr));
        }
        player.addToHand(game.goldDeck.draw().value_or(nullptr));
    }

    game.refillCentre();

    game.commonObjectives.push_back(&objectives[order[0]]);
    game.commonObjectives.push_back(&objectives[order[1]]);

    std::size_t next = 2;
    for (Player& player : game.players) {
        player.setSecretOptions({&objectives[order[next]], &objectives[order[next + 1]]});
        next += 2;
    }

    if (solo) {
        // Tybor's starting pile is four real cards, one per kingdom, out of the deck.
        game.solo = SoloOpponent();
        for (int kingdom = 1; kingdom <= 4; ++kingdom) {
            const Kingdom k = static_cast<Kingdom>(kingdom);
            if (game.resourceDeck.takeKingdom(k) != nullptr) {
                game.solo->takeResource(symbolOf(k));
            }
        }
    }
    return game;
}

GameMode Game::getMode() const { return mode; }

const SoloOpponent* Game::getSoloOpponent() const {
    return solo ? &*solo : nullptr;
}

int Game::getSecretChooser() const {
    for (std::size_t i = 0; i < players.size(); ++i) {
        if (players[i].getSecretObjective() == nullptr) return static_cast<int>(i);
    }
    return -1;
}

void Game::chooseSecretObjective(int optionIndex) {
    const int chooser = getSecretChooser();
    if (chooser < 0) throw Exception("everybody already has a secret objective");
    players[static_cast<std::size_t>(chooser)].chooseSecretObjective(optionIndex);
}

const std::vector<Player>& Game::getPlayers() const { return players; }

int Game::getCurrentPlayerIndex() const {
    return turnIndex % static_cast<int>(players.size());
}

int Game::getTurnIndex() const { return turnIndex; }

const std::array<const Card*, 4>& Game::getCentre() const { return centre; }

const std::vector<const Objective*>& Game::getCommonObjectives() const {
    return commonObjectives;
}

const Deck& Game::getResourceDeck() const { return resourceDeck; }

const Deck& Game::getGoldDeck() const { return goldDeck; }

TurnState Game::getTurnState() const { return turnState; }

bool Game::isFinished() const { return finished; }

bool Game::hasDrawSource() const {
    if (!resourceDeck.isEmpty() || !goldDeck.isEmpty()) return true;
    for (const Card* card : centre) {
        if (card != nullptr) return true;
    }
    return false;
}

std::vector<std::string> Game::getWinners() const {
    std::vector<std::string> winners;
    if (!finished) return winners;

    if (solo) {
        // A draw is a loss for the player.
        const bool won = players.front().getScore() > solo->getScore();
        winners.push_back(won ? players.front().getName() : "tybor");
        return winners;
    }

    int best = 0;
    for (const Player& player : players) {
        best = std::max(best, player.getScore());
    }
    for (const Player& player : players) {
        if (player.getScore() == best) winners.push_back(player.getName());
    }
    return winners;
}

std::vector<Coordinate> Game::getLegalPlacements(int playerIndex, int handIndex, Side side) const {
    if (playerIndex != getCurrentPlayerIndex()) return {};
    const Player& player = players[static_cast<std::size_t>(playerIndex)];
    return player.getBoard().getLegalPlacements(*player.getHandCard(handIndex), side);
}

void Game::playCard(int playerIndex, int handIndex, Side side, Coordinate position) {
    if (playerIndex != getCurrentPlayerIndex()) throw Exception("it is not your turn");
    if (turnState != TurnState::Place) throw Exception("you already played this turn");

    Player& player = players[static_cast<std::size_t>(playerIndex)];
    const Card* card = player.getHandCard(handIndex);
    if (!player.getBoard().canPlace(*card, side, position)) {
        throw Exception("you cannot place the card there");
    }

    const int covered = player.getBoard().place(*card, side, position);
    if (side == Side::Front) {
        player.addScore(card->placeScore(covered, player.getBoard().getVisibleSymbols()));
    }
    player.takeFromHand(handIndex);
    turnState = TurnState::Draw;
}

bool Game::canUseSpirit(int playerIndex) const {
    return players[static_cast<std::size_t>(playerIndex)].hasSpirit();
}

void Game::useSpirit(int playerIndex, int handIndex) {
    if (playerIndex != getCurrentPlayerIndex()) throw Exception("it is not your turn");
    Player& player = players[static_cast<std::size_t>(playerIndex)];
    if (!player.hasSpirit()) throw Exception("this player has no spirit left");
    player.empowerInHand(handIndex, player.getSpirit());
    player.spendSpirit();
}

void Game::drawCard(int playerIndex, DrawSource source) {
    if (playerIndex != getCurrentPlayerIndex()) throw Exception("it is not your turn");
    if (turnState != TurnState::Draw) throw Exception("play a card first");

    Player& player = players[static_cast<std::size_t>(playerIndex)];
    const int index = static_cast<int>(source);
    if (index < 4) {
        const Card* taken = centre[static_cast<std::size_t>(index)];
        if (taken == nullptr) throw Exception("that slot is empty");
        centre[static_cast<std::size_t>(index)] = nullptr;
        player.addToHand(taken);
        refillCentre();
    } else {
        Deck& deck = (source == DrawSource::ResourceDeck) ? resourceDeck : goldDeck;
        const std::optional<const Card*> drawn = deck.draw();
        if (!drawn) throw Exception("that deck is empty");
        player.addToHand(*drawn);
    }

    turnState = TurnState::Place;
    advanceTurn();
    if (solo) tyborTurn();
    checkEndTrigger();
    if ((lastTurnIndex >= 0 && turnIndex > lastTurnIndex) || !hasDrawSource()) finish();
}

void Game::refillCentre() {
    for (int slot = 0; slot < 4; ++slot) {
        if (centre[static_cast<std::size_t>(slot)] == nullptr) refillSlot(slot);
    }
}

// Slots 0 and 2 hold resource cards, 1 and 3 gold ones.
void Game::refillSlot(int slot) {
    Deck& deck = slot % 2 == 0 ? resourceDeck : goldDeck;
    centre[static_cast<std::size_t>(slot)] = deck.draw().value_or(nullptr);
}

void Game::advanceTurn() { ++turnIndex; }

// Each of the two columns is resolved on its own, first match wins.
void Game::tyborTurn() {
    for (int slot = 0; slot < 4; slot += 2) {
        const Card* resource = centre[static_cast<std::size_t>(slot)];
        const Card* gold = centre[static_cast<std::size_t>(slot + 1)];

        if (gold != nullptr && solo->canPay(*gold)) {
            solo->addScore(gold->getPoints());
            refillSlot(slot + 1);
            continue;
        }
        if (gold != nullptr && (gold->getPoints() == 5 || matchesObjective(*gold))) {
            solo->takeResource(symbolOf(*gold->getKingdom()));
            refillSlot(slot + 1);
            continue;
        }
        if (resource != nullptr) {
            solo->takeResource(symbolOf(*resource->getKingdom()));
            refillSlot(slot);
        }
    }
}

// A gold card matches an objective through its kingdom, or through an object in
// one of its corners when the objective counts objects.
bool Game::matchesObjective(const Card& card) const {
    const std::optional<Kingdom> kingdom = card.getKingdom();
    for (const Objective* objective : commonObjectives) {
        const ObjectiveShape shape = shapeOf(*objective);
        const ObjectiveKind kind = shape.kind;
        if (kind == ObjectiveKind::ObjectSet || kind == ObjectiveKind::ObjectPairs) {
            for (int corner = 0; corner < 4; ++corner) {
                const Symbol symbol =
                    card.getCorner(Side::Front, static_cast<CornerPosition>(corner));
                const bool named =
                    kind == ObjectiveKind::ObjectSet ? isObject(symbol) : symbol == shape.first;
                if (named) return true;
            }
        } else if (kingdom && symbolOf(*kingdom) == shape.first) {
            return true;
        }
    }
    return false;
}

void Game::checkEndTrigger() {
    if (lastTurnIndex >= 0) return;

    const bool reached = std::any_of(players.begin(), players.end(),
                                     [](const Player& p) { return p.getScore() >= 20; });
    if (reached || (resourceDeck.isEmpty() && goldDeck.isEmpty())) {
        const int n = static_cast<int>(players.size());
        lastTurnIndex = (turnIndex / n) * n + 2 * n - 1;
    }
}

void Game::finish() {
    if (finished) return;
    finished = true;

    for (int index = 0; index < static_cast<int>(players.size()); ++index) {
        players[static_cast<std::size_t>(index)].addScore(playerObjectiveScore(*this, index));
    }
}

void Game::print(std::ostream& out) const {
    out << "turn " << turnIndex << ' '
        << (turnState == TurnState::Place ? "place" : "draw") << ' '
        << "resource " << resourceDeck << ' ' << "gold " << goldDeck << '\n';
    for (const Player& player : players) {
        out << "  " << player << '\n';
    }
    if (solo) {
        out << "  tybor " << solo->getScore() << "pt";
        for (int kingdom = 1; kingdom <= 4; ++kingdom) {
            out << ' ' << toString(static_cast<Kingdom>(kingdom)) << '['
                << solo->getResourceCount(static_cast<Kingdom>(kingdom)) << ']';
        }
        out << '\n';
    }
}

std::ostream& operator<<(std::ostream& out, const Card& card) {
    card.print(out);
    return out;
}

std::ostream& operator<<(std::ostream& out, const Objective& objective) {
    objective.print(out);
    return out;
}

std::ostream& operator<<(std::ostream& out, const Deck& deck) {
    deck.print(out);
    return out;
}

std::ostream& operator<<(std::ostream& out, const PlacedCard& placed) {
    placed.print(out);
    return out;
}

std::ostream& operator<<(std::ostream& out, const Board& board) {
    board.print(out);
    return out;
}

std::ostream& operator<<(std::ostream& out, const Player& player) {
    player.print(out);
    return out;
}

std::ostream& operator<<(std::ostream& out, const Game& game) {
    game.print(out);
    return out;
}

}   // namespace codex
