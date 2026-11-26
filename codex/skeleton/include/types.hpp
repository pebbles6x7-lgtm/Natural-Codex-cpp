#pragma once

// Value types. Nothing here depends on the rest of the project.

#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>

namespace codex {

// exception

// Thrown when a player asks for something the rules do not allow. The message
// is written for the player and shown as is.
class Exception {
public:
    explicit Exception(std::string info);
    const std::string& getInfo() const;

private:
    std::string info;
};

// enums

// Kingdom and Object reuse the Symbol values, so converting is a plain cast and the
// counts array is indexed directly. Symbol: -1 hidden, 0 empty, 1..4 kingdoms,
// 5..7 objects.
enum class Symbol : std::int8_t {
    Hidden = -1,
    None = 0,
    Fungi = 1,
    Plant = 2,
    Animal = 3,
    Insect = 4,
    Feather = 5,
    Potion = 6,
    Scroll = 7,
};

enum class Kingdom : std::int8_t { Fungi = 1, Plant = 2, Animal = 3, Insect = 4 };
enum class Object : std::int8_t { Feather = 5, Potion = 6, Scroll = 7 };

enum class Side : std::uint8_t { Front = 0, Back = 1 };

// The number is the index into kOffsets, so the order matters.
//   0 top left    1 top right
//   2 bottom left 3 bottom right
enum class CornerPosition : std::uint8_t {
    TopLeft = 0,
    TopRight = 1,
    BottomLeft = 2,
    BottomRight = 3,
};

enum class CardKind : std::uint8_t { Resource = 0, Gold = 1, Starter = 2 };

enum class GameMode : std::uint8_t { Multi = 0, Solo = 1 };

// How an objective counts. The symbols it needs are stored on the card itself.
enum class ObjectiveKind : std::uint8_t {
    Diagonal = 0,
    Elbow = 1,
    KingdomTriples = 2,
    ObjectSet = 3,
    ObjectPairs = 4,
};

// Fixed and PerCoveredCorner first, then the three object variants in the same
// order as Object, so "which object" is an offset from PerFeather.
// The orientation of a pattern, taken straight from the card data.
enum class Direction : std::uint8_t {
    None = 0,
    BottomRightCorner = 1,
    BottomLeftCorner = 2,
    TopRightCorner = 3,
    TopLeftCorner = 4,
    BottomLeftToTopRight = 5,
    TopLeftToBottomRight = 6,
};

enum class GoldScoring : std::uint8_t {
    Fixed = 0,
    PerCoveredCorner = 1,
    PerFeather = 2,
    PerPotion = 3,
    PerScroll = 4,
};

// The four face up slots come first so they index the centre array directly.
enum class DrawSource : std::uint8_t {
    ResourceSlot1 = 0,
    ResourceSlot2 = 1,
    GoldSlot1 = 2,
    GoldSlot2 = 3,
    ResourceDeck = 4,
    GoldDeck = 5,
};

enum class Phase : std::uint8_t { Observe, Place, Draw };
enum class Color : std::uint8_t {
    Default, Black, Red, Green, Yellow, Blue, Magenta, Cyan, White, Gray,
};

inline constexpr bool isKingdom(Symbol s) {
    return s >= Symbol::Fungi && s <= Symbol::Insect;
}

inline constexpr bool isObject(Symbol s) {
    return s >= Symbol::Feather && s <= Symbol::Scroll;
}

inline constexpr Symbol symbolOf(Kingdom k) { return static_cast<Symbol>(k); }
inline constexpr Symbol symbolOf(Object o) { return static_cast<Symbol>(o); }

std::string_view toString(Symbol s);
std::string_view toString(Kingdom k);
std::string_view toString(Object o);

// geometry

class Coordinate {
public:
    constexpr Coordinate(int x, int y);
    constexpr int getX() const;
    constexpr int getY() const;
    constexpr Coordinate operator+(const Coordinate& other) const;
    constexpr bool operator==(const Coordinate& other) const;
    constexpr bool operator!=(const Coordinate& other) const;
    void print(std::ostream& out) const;

private:
    int x;
    int y;
};

// A point has no natural order; this one exists only for containers, x first.
struct CoordinateLess {
    constexpr bool operator()(const Coordinate& a, const Coordinate& b) const;
};

constexpr Coordinate::Coordinate(int x, int y) : x(x), y(y) {}
constexpr int Coordinate::getX() const { return x; }
constexpr int Coordinate::getY() const { return y; }

constexpr Coordinate Coordinate::operator+(const Coordinate& other) const {
    return Coordinate{x + other.x, y + other.y};
}

constexpr bool Coordinate::operator==(const Coordinate& other) const {
    return x == other.x && y == other.y;
}

constexpr bool Coordinate::operator!=(const Coordinate& other) const {
    return !(*this == other);
}

constexpr bool CoordinateLess::operator()(const Coordinate& a, const Coordinate& b) const {
    return a.getX() < b.getX() || (a.getX() == b.getX() && a.getY() < b.getY());
}

using Offset = Coordinate;

inline constexpr std::array<Offset, 4> kOffsets = {
    Offset{-1, -1},   // 0 top left
    Offset{+1, -1},   // 1 top right
    Offset{-1, +1},   // 2 bottom left
    Offset{+1, +1},   // 3 bottom right
};

inline constexpr Offset offsetOf(CornerPosition p) {
    return kOffsets[static_cast<int>(p)];
}

// Row major numbering with two columns: the opposite corner is 3 - p.
inline constexpr CornerPosition opposite(CornerPosition p) {
    return static_cast<CornerPosition>(3 - static_cast<int>(p));
}

inline constexpr CornerPosition cornerOf(Offset o) {
    for (int i = 0; i < 4; ++i) {
        if (kOffsets[i] == o) return static_cast<CornerPosition>(i);
    }
    return CornerPosition::TopLeft;
}

// symbol bag

// One slot per Symbol value; slot 0 is the empty corner and stays zero.
class SymbolCounts {
public:
    SymbolCounts();
    SymbolCounts(int fungi, int plant, int animal, int insect);

    int getKingdomCount(Kingdom k) const;
    int getObjectCount(Object o) const;
    int getCount(Symbol s) const;

    void add(Symbol s, int n = 1);
    bool contains(const SymbolCounts& required) const;

    SymbolCounts operator+(const SymbolCounts& other) const;

    void print(std::ostream& out) const;

private:
    std::array<int, 8> counts;
};

std::ostream& operator<<(std::ostream& out, const Coordinate& c);
std::ostream& operator<<(std::ostream& out, const SymbolCounts& s);

}   // namespace codex
