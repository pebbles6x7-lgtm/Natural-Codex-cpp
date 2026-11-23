#pragma once

// Composition root. The only place that reads the compiled card table;
// main hands it to Game::create, so tests can hand over their own cards.

#include <memory>
#include <vector>

#include "data.hpp"
#include "model.hpp"

namespace codex {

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

}   // namespace codex
