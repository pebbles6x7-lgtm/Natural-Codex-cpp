#pragma once

// View layer. Paints a canvas; never modifies the game.

#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

#include "control.hpp"
#include "model.hpp"

namespace codex {

// A rectangle of the canvas, in characters.
class Rect {
public:
    Rect(int column, int row, int width, int height);

    int getColumn() const;
    int getRow() const;
    int getWidth() const;
    int getHeight() const;

private:
    int column;
    int row;
    int width;
    int height;
};

// Where the screen goes, given the size of the canvas. Rebuilt once per frame,
// so the renderer never repeats a coordinate and a resize only touches this class.
class Layout {
public:
    Layout(int columns, int rows);

    const Rect& getBoard() const;
    const Rect& getPanel() const;
    const Rect& getCentre() const;
    const Rect& getHand() const;

    int getMessageRow() const;

    // Cards of the hand and of the centre share one row of slots.
    int getSlotColumn(int index) const;

private:
    Rect board;
    Rect panel;
    Rect centre;
    Rect hand;
    int messageRow;
};

class Canvas {
public:
    Canvas(int columns, int rows);

    int getColumns() const;
    int getRows() const;

    // Grows or shrinks the buffer, keeping the shape in step with the window.
    void resize(int columns, int rows);

    void clear();
    void setClip(const Rect& area);
    void resetClip();
    void put(int column, int row, std::string_view text, Color color = Color::Default);


    std::string toAnsi(const Canvas& previous) const;

    void print(std::ostream& out) const;

private:
    int columns;
    int rows;
    Rect clip;
    std::vector<char32_t> chars;
    std::vector<Color> colors;
};

void render(const Game& game, const Session& session, Canvas& canvas);
void renderMenu(Canvas& canvas, bool help = false);
void renderWaiting(const Game& game, int activeSeat, Canvas& canvas);
void renderHandoff(const std::string& name, Canvas& canvas);
std::string_view phaseControls(const Game& game, const Session& session);

class Terminal {
public:
    Terminal();
    ~Terminal();
    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    int getColumns() const;
    int getRows() const;
    bool isInteractive() const;

    // Arrow keys are reported as U, D, L and R.
    char readKey();
    void draw(const Canvas& canvas);
    void restore();

private:
    Canvas previous;
};

}   // namespace codex
