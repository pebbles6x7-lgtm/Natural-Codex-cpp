#pragma once

// Logic layer. Nothing here knows about rendering.

#include <array>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "types.hpp"

namespace codex {

// cards

// Only the corners and the value; everything else belongs to a subclass.
class Card {
public:
    virtual ~Card() = default;

    int getId() const;
    int getPoints() const;

    Symbol getCorner(Side s, CornerPosition p) const;

    virtual CardKind getKind() const = 0;
    virtual std::optional<Kingdom> getKingdom() const = 0;

    // Not corners: a permanent resource cannot be covered.
    virtual std::vector<Symbol> getPermanent(Side s) const = 0;

    virtual bool canPay(const SymbolCounts& visibleBefore) const;

    virtual int placeScore(int coveredCorners, const SymbolCounts& visibleAfter) const;

    virtual void print(std::ostream& out) const;

    Card(const Card&) = delete;
    Card& operator=(const Card&) = delete;

protected:
    Card(int id, std::array<std::array<Symbol, 4>, 2> corners, int points);

private:
    int id;
    std::array<std::array<Symbol, 4>, 2> corners;
    int points;
};

class ResourceCard : public Card {
public:
    ResourceCard(int id, Kingdom kingdom,
                 std::array<std::array<Symbol, 4>, 2> corners, int points);

    CardKind getKind() const override;
    std::optional<Kingdom> getKingdom() const override;
    std::vector<Symbol> getPermanent(Side s) const override;

private:
    Kingdom kingdom;
};

// The starter card is the only one whose front carries permanent resources,
// and the only one with no kingdom.
class StarterCard : public Card {
public:
    StarterCard(int id,
                std::array<std::array<Symbol, 4>, 2> corners,
                std::vector<Symbol> frontPermanent);

    CardKind getKind() const override;
    std::optional<Kingdom> getKingdom() const override;
    std::vector<Symbol> getPermanent(Side s) const override;

private:
    std::vector<Symbol> frontPermanent;
};

class GoldCard : public Card {
public:
    GoldCard(int id, Kingdom kingdom,
             std::array<std::array<Symbol, 4>, 2> corners, int points,
             SymbolCounts cost, GoldScoring scoring);

    CardKind getKind() const override;
    std::optional<Kingdom> getKingdom() const override;
    std::vector<Symbol> getPermanent(Side s) const override;

    bool canPay(const SymbolCounts& visibleBefore) const override;
    int placeScore(int coveredCorners, const SymbolCounts& visibleAfter) const override;

    const SymbolCounts& getCost() const;
    GoldScoring getScoring() const;

    void print(std::ostream& out) const override;

private:
    Kingdom kingdom;
    SymbolCounts cost;
    GoldScoring scoring;
};

SymbolCounts symbolsOf(const Card& card, Side side);

// A card with one more permanent symbol: a spirit attached to it. The wrapped card
// stays untouched and shared, so the decorator forwards everything it does not
// change, and only the permanent symbols grow.
class SpiritCard : public Card {
public:
    SpiritCard(const Card& inner, Symbol spirit);

    CardKind getKind() const override;
    std::optional<Kingdom> getKingdom() const override;
    std::vector<Symbol> getPermanent(Side s) const override;

    bool canPay(const SymbolCounts& visibleBefore) const override;
    int placeScore(int coveredCorners, const SymbolCounts& visibleAfter) const override;

    const Card& getInner() const;
    Symbol getSpirit() const;

private:
    const Card& inner;
    Symbol spirit;
};

// The decorated card, created once per (card, spirit) pair and shared afterwards, so
// the deck, the hands and the board keep storing plain pointers.
const Card* empower(const Card& card, Symbol spirit);

// objectives

// Identity, value and the rule it counts by: how to score, and the two symbols the
// pattern needs.
class Objective {
public:
    Objective(int id, std::string name, int points);

    int getId() const;
    const std::string& getName() const;
    int getPoints() const;

    void print(std::ostream& out) const;

private:
    int id;
    std::string name;
    int points;
};

// What an objective asks for. The card stores only its identity and its worth, so a
// card and its rule cannot drift apart: the rule is bound to the id in one place.
struct ObjectiveShape {
    ObjectiveKind kind;
    Symbol first;
    Symbol second;
    Direction direction;
};

ObjectiveShape shapeOf(const Objective& objective);

// deck

class Deck {
public:
    Deck();
    Deck(std::vector<const Card*> cards, std::uint32_t seed);

    std::optional<const Card*> draw();
    bool isEmpty() const;
    int getSize() const;

    // Removes the topmost card of that kingdom, for solo setup.
    const Card* takeKingdom(Kingdom kingdom);

    void print(std::ostream& out) const;

private:
    std::vector<const Card*> cards;
};

// board

// One placement. The covered flags belong to the placement, not to the card.
// The draw order is the position in the board vector, so it is not stored.
class PlacedCard {
public:
    PlacedCard(Coordinate position, const Card* card, Side side);

    Coordinate getPosition() const;
    const Card* getCard() const;
    Side getSide() const;

    bool isCovered(CornerPosition p) const;
    void markCovered(CornerPosition p);

    void print(std::ostream& out) const;

private:
    Coordinate position;
    const Card* card;
    Side side;
    std::array<bool, 4> covered;
};

class Board {
public:
    Board(const Card& starter, Side side);

    const PlacedCard* getPlacedCard(Coordinate c) const;
    bool isOccupied(Coordinate c) const;
    int getCoveredCount(Coordinate c) const;
    bool canPlace(const Card& card, Side side, Coordinate c) const;

    // Enumerates the maintained frontier, then filters by the gold requirement.
    // Linear in the frontier size, not in the number of cards.
    std::vector<Coordinate> getLegalPlacements(const Card& card, Side side) const;

    const SymbolCounts& getVisibleSymbols() const;
    const std::vector<PlacedCard>& getCards() const;
    const std::set<Coordinate, CoordinateLess>& getFrontier() const;

    int place(const Card& card, Side side, Coordinate c);

    void print(std::ostream& out) const;

private:
    void addAnchoredNeighbours(const PlacedCard& placed);

    std::vector<PlacedCard> cards;
    SymbolCounts visible;
    std::set<Coordinate, CoordinateLess> frontier;   // cache: empty cells with at least one anchor
};

// player

class Player {
public:
    Player(std::string name, const Card& starter, Side starterSide,
           Symbol spirit = Symbol::None);

    const std::string& getName() const;
    Board& getBoard();
    const Board& getBoard() const;

    int getHandSize() const;
    const Card* getHandCard(int index) const;
    const std::vector<const Card*>& getHand() const;
    void addToHand(const Card* card);
    const Card* takeFromHand(int index);

    void setSecretOptions(std::vector<const Objective*> options);
    const std::vector<const Objective*>& getSecretOptions() const;
    void chooseSecretObjective(int index);
    const Objective* getSecretObjective() const;

    int getScore() const;
    void addScore(int points);

    // The spirit this player was dealt, and whether it has been used yet. One spirit
    // per player per game: it empowers one card of the hand, once.
    Symbol getSpirit() const;
    bool hasSpirit() const;
    void spendSpirit();

    // Replaces one hand card with its decorated version. The spirit is spent by the
    // caller, so this stays a pure hand edit.
    void empowerInHand(int index, Symbol symbol);

    void print(std::ostream& out) const;

private:
    std::string name;
    Board board;
    std::vector<const Card*> hand;
    std::vector<const Objective*> secretOptions;
    const Objective* secretObjective;
    int score;
    Symbol spirit;
    bool spiritUsed;
};

// solo

// Tybor Kwelein. He has no board and no hand: he only ever gains a card per round
// and pays for gold cards out of that pile, so his resources never go down.
class SoloOpponent {
public:
    SoloOpponent();

    int getScore() const;
    int getResourceCount(Kingdom kingdom) const;

    bool canPay(const Card& card) const;
    void takeResource(Symbol kingdom);
    void addScore(int points);

private:
    SymbolCounts resources;
    int score;
};

// game

enum class TurnState : std::uint8_t { Place, Draw };

class GameBuilder;

class Game {
public:

    GameMode getMode() const;

    // Null in a multi player game.
    const SoloOpponent* getSoloOpponent() const;

    // The player who still has to pick a secret objective, -1 once everybody has one.
    int getSecretChooser() const;
    void chooseSecretObjective(int optionIndex);

    const std::vector<Player>& getPlayers() const;
    int getCurrentPlayerIndex() const;
    int getTurnIndex() const;
    const std::array<const Card*, 4>& getCentre() const;
    const std::vector<const Objective*>& getCommonObjectives() const;
    const Deck& getResourceDeck() const;
    const Deck& getGoldDeck() const;
    TurnState getTurnState() const;
    bool isFinished() const;

    // False once the decks and the centre are exhausted: nothing is left to take.
    bool hasDrawSource() const;

    // Meaningful once the game is finished; returns several names on a tie.
    std::vector<std::string> getWinners() const;

    std::vector<Coordinate> getLegalPlacements(int playerIndex, int handIndex, Side side) const;

    // Throws Exception when the player asks for something the rules forbid.
    void playCard(int playerIndex, int handIndex, Side side, Coordinate position);
    void drawCard(int playerIndex, DrawSource source);

    // A player may spend their single spirit on one card of their hand, and that card
    // keeps the extra symbol for the rest of the game.
    bool canUseSpirit(int playerIndex) const;
    void useSpirit(int playerIndex, int handIndex);

    void print(std::ostream& out) const;

private:
    // Only the builder assembles a game: the deal order is an invariant, and it
    // lives in one place instead of in every caller.
    friend class GameBuilder;

    Game();
    void refillCentre();
    void refillSlot(int slot);
    void advanceTurn();
    void checkEndTrigger();
    void finish();
    void tyborTurn();
    bool matchesObjective(const Card& card) const;

    GameMode mode;
    std::optional<SoloOpponent> solo;
    std::vector<Player> players;
    Deck resourceDeck;
    Deck goldDeck;
    std::array<const Card*, 4> centre;
    std::vector<const Objective*> commonObjectives;
    int turnIndex;
    int lastTurnIndex;      // -1 until the end has been triggered
    TurnState turnState;
    bool finished;
};

// Assembles a game. One deal protocol, two recipes: a table of human players, or a
// single human against the automa. Construction stays here so no caller can deal in
// the wrong order, which would put the same card in two hands.
class GameBuilder {
public:
    GameBuilder(const std::vector<std::unique_ptr<Card>>& cards,
                const std::vector<Objective>& objectives,
                std::uint32_t seed);

    // The human seats, in turn order.
    GameBuilder& withPlayers(std::vector<std::string> playerNames);

    // The solo recipe: one human seat, and Tybor draws his four starting resources.
    GameBuilder& withSolo(std::string name);

    Game build() const;

private:
    // Splits the compiled table by kind, which is what the decks are built from.
    void sortCards(std::vector<const Card*>& starters, std::vector<const Card*>& resources,
                   std::vector<const Card*>& golds) const;

    const std::vector<std::unique_ptr<Card>>& cards;
    const std::vector<Objective>& objectives;
    std::uint32_t seed;
    std::vector<std::string> names;
    bool solo;
};

// Points this objective is worth on this board.
int scoreObjective(const Objective& objective, const Board& board);

// The kingdom a card belongs to, or None for a starter card.
Symbol kingdomOf(const Card& card);

// How many cards of one kingdom continue from a cell in a step, not counting it.
int runLength(const Board& board, Coordinate cell, Coordinate step, Symbol kingdom);

// The sum of a list of objectives on one board.
int objectiveSum(const Board& board, const std::vector<const Objective*>& objectives);

// Where a pattern points: the step of a line, and where the two cards of an elbow
// sit relative to its single card. Both are zero when the direction does not apply.
Coordinate lineStep(Direction direction);
Coordinate elbowArms(Direction direction);

// The sum of the three objectives one player holds.
int playerObjectiveScore(const Game& game, int playerIndex);

std::ostream& operator<<(std::ostream& out, const Card& card);
std::ostream& operator<<(std::ostream& out, const Objective& objective);
std::ostream& operator<<(std::ostream& out, const Deck& deck);
std::ostream& operator<<(std::ostream& out, const PlacedCard& placed);
std::ostream& operator<<(std::ostream& out, const Board& board);
std::ostream& operator<<(std::ostream& out, const Player& player);
std::ostream& operator<<(std::ostream& out, const Game& game);

}   // namespace codex
