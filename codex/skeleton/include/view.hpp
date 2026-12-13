#pragma once

#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

#include "control.hpp"
#include "model.hpp"

namespace codex {

// Rect: a rectangle of the console in cells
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

// Layout: the regions of one screen, computed once per terminal size
class Layout {
public:
    Layout(int columns, int rows);

    const Rect& getBoard() const;
    const Rect& getPanel() const;
    const Rect& getCentre() const;
    const Rect& getHand() const;

    int getMessageRow() const;

    int getSlotColumn(int index) const;

private:
    Rect board;
    Rect panel;
    Rect centre;
    Rect hand;
    int messageRow;
};

// Canvas: a grid of characters and colours that becomes one frame
class Canvas {
public:
    Canvas(int columns, int rows);

    int getColumns() const;
    int getRows() const;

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

// Terminal: the console itself: size, raw keys, diffed output, restored on exit
class Terminal {
public:
    Terminal();
    ~Terminal();
    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    int getColumns() const;
    int getRows() const;
    bool isInteractive() const;

    char readKey();
    void draw(const Canvas& canvas);
    void restore();

private:
    Canvas previous;
};

}
