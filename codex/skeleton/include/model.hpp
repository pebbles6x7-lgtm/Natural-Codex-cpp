#pragma once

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

// Card: the structure every card shares: an id, the two faces of four corners, a printed value
class Card {
public:
    virtual ~Card() = default;

    int getId() const;
    int getPoints() const;

    Symbol getCorner(Side s, CornerPosition p) const;

    virtual CardKind getKind() const = 0;
    virtual std::optional<Kingdom> getKingdom() const = 0;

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

// ResourceCard: a plain card: one kingdom, no cost, no condition
class ResourceCard : public Card {
public:
    ResourceCard(int id, std::optional<Kingdom> kingdom,
                 std::array<std::array<Symbol, 4>, 2> corners, int points);

    CardKind getKind() const override;
    std::optional<Kingdom> getKingdom() const override;
    std::vector<Symbol> getPermanent(Side s) const override;

private:
    std::optional<Kingdom> kingdom;
};

// StarterCard: the card each player places before the first turn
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

// GoldCard: a card that must pay its cost first and scores by one of five rules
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

// Objective: the printed identity of an objective: an id, a name, a value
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

struct ObjectiveShape {
    ObjectiveKind kind;
    Symbol first;
    Symbol second;
    Direction direction;
};

ObjectiveShape shapeOf(const Objective& objective);

// Deck: an ordered pile: one seed, one shuffle, draws from the top
class Deck {
public:
    Deck();
    Deck(std::vector<const Card*> cards, std::uint32_t seed);

    std::optional<const Card*> draw();
    bool isEmpty() const;
    int getSize() const;

    const Card* takeKingdom(Kingdom kingdom);

    void print(std::ostream& out) const;

private:
    std::vector<const Card*> cards;
};

// PlacedCard: a card on the board: where it sits, which side, and which corners are covered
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

// Board: positions and the symbols they show, with the empty anchored cells cached
class Board {
public:
    Board(const Card& starter, Side side);

    const PlacedCard* getPlacedCard(Coordinate c) const;
    bool isOccupied(Coordinate c) const;
    int getCoveredCount(Coordinate c) const;
    bool canPlace(const Card& card, Side side, Coordinate c) const;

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
    std::set<Coordinate, CoordinateLess> frontier;
};

// Player: one seat's private state: board, hand, secret objective, score
class Player {
public:
    Player(std::string name, const Card& starter, Side starterSide);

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

    std::optional<Kingdom> getSpiritColor() const;
    void declareSpiritColor(Kingdom kingdom);
    const Objective* getSecretObjective() const;

    int getScore() const;
    void addScore(int points);

    void print(std::ostream& out) const;

private:
    std::string name;
    Board board;
    std::vector<const Card*> hand;
    std::vector<const Objective*> secretOptions;
    const Objective* secretObjective;
    std::optional<Kingdom> spiritColor;
    int score;
};

// SoloOpponent: the automa: four resource piles and a score, no board and no hand
class SoloOpponent {
public:
    explicit SoloOpponent(SoloLevel level = SoloLevel::Normal);

    int getScore() const;
    SoloLevel getLevel() const;
    int getResourceCount(Kingdom kingdom) const;

    bool canPay(const Card& card) const;
    void takeResource(Symbol kingdom);
    void addScore(int points);

private:
    SymbolCounts resources;
    int score;
    SoloLevel level;
};

enum class TurnState : std::uint8_t { Place, Draw };

class GameBuilder;

// Game: the turn: whose turn it is, the centre, the decks and the two end conditions
class Game {
public:
    GameMode getMode() const;

    const SoloOpponent* getSoloOpponent() const;

    int getSecretChooser() const;
    void chooseSecretObjective(int optionIndex);

    int getSpiritChooser() const;
    void declareSpirit(Kingdom kingdom);

    const std::vector<Player>& getPlayers() const;
    int getCurrentPlayerIndex() const;
    int getTurnIndex() const;
    const std::array<const Card*, 4>& getCentre() const;
    const std::vector<const Objective*>& getCommonObjectives() const;
    const Deck& getResourceDeck() const;
    const Deck& getGoldDeck() const;
    TurnState getTurnState() const;
    bool isFinished() const;

    bool hasDrawSource() const;

    std::vector<std::string> getWinners() const;

    std::vector<Coordinate> getLegalPlacements(int playerIndex, int handIndex, Side side) const;

    void playCard(int playerIndex, int handIndex, Side side, Coordinate position);
    void drawCard(int playerIndex, DrawSource source);

    void print(std::ostream& out) const;

private:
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
    int lastTurnIndex;
    TurnState turnState;
    bool finished;
    bool awaitingSpirit = false;
};

// GameBuilder: the only way to assemble a game, so the deal order lives in one place
class GameBuilder {
public:
    GameBuilder(const std::vector<std::unique_ptr<Card>>& cards,
                const std::vector<Objective>& objectives,
                std::uint32_t seed);

    GameBuilder& withPlayers(std::vector<std::string> playerNames);

    GameBuilder& withSolo(std::string name, SoloLevel level = SoloLevel::Normal);

    Game build() const;

private:
    void sortCards(std::vector<const Card*>& starters, std::vector<const Card*>& resources,
                   std::vector<const Card*>& golds) const;

    const std::vector<std::unique_ptr<Card>>& cards;
    const std::vector<Objective>& objectives;
    std::uint32_t seed;
    std::vector<std::string> names;
    bool solo;
    SoloLevel level = SoloLevel::Normal;
};

int scoreObjective(const Objective& objective, const Board& board,
                   std::optional<Kingdom> spiritColor = std::nullopt);

Symbol kingdomOf(const Card& card);

bool isSpiritCard(const Card& card);

int runLength(const Board& board, Coordinate cell, Coordinate step, Symbol kingdom,
              std::optional<Kingdom> spiritColor = std::nullopt);

int objectiveSum(const Board& board, const std::vector<const Objective*>& objectives,
                 std::optional<Kingdom> spiritColor = std::nullopt);

Coordinate lineStep(Direction direction);
Coordinate elbowArms(Direction direction);

int playerObjectiveScore(const Game& game, int playerIndex);

std::ostream& operator<<(std::ostream& out, const Card& card);
std::ostream& operator<<(std::ostream& out, const Objective& objective);
std::ostream& operator<<(std::ostream& out, const Deck& deck);
std::ostream& operator<<(std::ostream& out, const PlacedCard& placed);
std::ostream& operator<<(std::ostream& out, const Board& board);
std::ostream& operator<<(std::ostream& out, const Player& player);
std::ostream& operator<<(std::ostream& out, const Game& game);

}
