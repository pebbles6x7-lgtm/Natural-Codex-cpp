#include "library.hpp"

namespace codex {

CardLibrary::CardLibrary() = default;

CardLibrary& CardLibrary::getInstance() {
    static CardLibrary instance;
    return instance;
}

const std::vector<std::unique_ptr<Card>>& CardLibrary::getCards() const { return data::cards(); }

const std::vector<Objective>& CardLibrary::getObjectives() const { return data::objectives(); }

}   // namespace codex
