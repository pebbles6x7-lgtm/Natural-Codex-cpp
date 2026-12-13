#pragma once

#include <memory>
#include <vector>

#include "data.hpp"
#include "model.hpp"

namespace codex {

// CardLibrary: the one owner of the card and objective tables
class CardLibrary {
public:
    static CardLibrary& getInstance();

    const std::vector<std::unique_ptr<Card>>& getCards() const;
    const std::vector<Objective>& getObjectives() const;

private:
    CardLibrary();
    CardLibrary(const CardLibrary&) = delete;
    CardLibrary& operator=(const CardLibrary&) = delete;
};

}
