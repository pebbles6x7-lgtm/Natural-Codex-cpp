#include "types.hpp"

#include <ostream>
#include <utility>

namespace codex {

namespace {

constexpr std::array<std::string_view, 9> kSymbolNames = {
    "hidden", "empty", "fungi", "plant", "animal", "insect",
    "feather", "potion", "scroll",
};

}

Exception::Exception(std::string info) : info(std::move(info)) {}

const std::string& Exception::getInfo() const { return info; }

void Coordinate::print(std::ostream& out) const {
    out << '(' << x << ',' << y << ')';
}

std::ostream& operator<<(std::ostream& out, const Coordinate& c) {
    c.print(out);
    return out;
}

std::string_view toString(Symbol s) {
    return kSymbolNames[static_cast<std::size_t>(s) + 1];
}

std::string_view toString(Kingdom k) { return toString(symbolOf(k)); }

std::string_view toString(Object o) { return toString(symbolOf(o)); }

SymbolCounts::SymbolCounts() : counts{} {}

SymbolCounts::SymbolCounts(int fungi, int plant, int animal, int insect) : counts{} {
    counts[static_cast<std::size_t>(Symbol::Fungi)] = fungi;
    counts[static_cast<std::size_t>(Symbol::Plant)] = plant;
    counts[static_cast<std::size_t>(Symbol::Animal)] = animal;
    counts[static_cast<std::size_t>(Symbol::Insect)] = insect;
}

int SymbolCounts::getKingdomCount(Kingdom k) const {
    return counts[static_cast<std::size_t>(k)];
}

int SymbolCounts::getObjectCount(Object o) const {
    return counts[static_cast<std::size_t>(o)];
}

int SymbolCounts::getCount(Symbol s) const {
    if (s == Symbol::Hidden) return 0;
    return counts[static_cast<std::size_t>(s)];
}

void SymbolCounts::add(Symbol s, int n) {

    if (s <= Symbol::None) return;
    counts[static_cast<std::size_t>(s)] += n;
}

bool SymbolCounts::contains(const SymbolCounts& required) const {
    for (std::size_t i = 1; i < counts.size(); ++i) {
        if (counts[i] < required.counts[i]) return false;
    }
    return true;
}

SymbolCounts SymbolCounts::operator+(const SymbolCounts& other) const {
    SymbolCounts sum;
    for (std::size_t i = 0; i < counts.size(); ++i) {
        sum.counts[i] = counts[i] + other.counts[i];
    }
    return sum;
}

void SymbolCounts::print(std::ostream& out) const {
    for (std::size_t i = 1; i < counts.size(); ++i) {
        if (counts[i] == 0) continue;
        out << toString(static_cast<Symbol>(i)) << ' ' << counts[i] << ' ';
    }
}

std::ostream& operator<<(std::ostream& out, const SymbolCounts& s) {
    s.print(out);
    return out;
}

}
