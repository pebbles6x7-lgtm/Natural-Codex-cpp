#include "view.hpp"

#include "recommend.hpp"

#include <algorithm>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <conio.h>
#else
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace codex {

namespace {

constexpr int kCanvasWidth = 100;
constexpr int kCanvasHeight = 30;

// Card geometry, in characters: nine wide, three tall, one column of overlap.
constexpr int kCardWidth = 9;
constexpr int kCardHeight = 3;
// A card is three cells by three cells, drawn three columns and one row per cell.
// Two neighbouring cells are one step apart, so a step is six columns and two rows
// and the cards share exactly one cell.
constexpr int kPitchX = 6;
constexpr int kPitchY = 2;
// A slot is a frame around a nine wide card, plus one free column for its number.
constexpr int kSlotPitch = 15;
// A region prints its name first, so the first card starts after the label.
constexpr int kFirstSlotColumn = 10;

// The frame keeps one free column on each side of the card, so a neighbour or a
// shifted glyph can never cut into it.
constexpr int kFrameMargin = 2;

// Inside a card, in columns and rows. The bar stops one column short of each
// corner so that an icon survives a neighbour overlapping it.
constexpr int kCornerLeft = 0;
constexpr int kCornerRight = kCardWidth - 1;
constexpr int kBarFirst = 3;
constexpr int kBarLast = 5;
constexpr int kValueColumn = 4;
constexpr int kMiddleRow = 1;
constexpr int kBottomRow = 2;

// The side panel is the one region with a fixed width, because it holds a box of
// a fixed size.
constexpr int kPanelWidth = 26;
constexpr int kFactBoxWidth = 21;
constexpr int kFactBoxHeight = 5;

const char* ansiColor(Color color) {
    switch (color) {
        case Color::Default: return "\x1b[39m";
        case Color::Black:   return "\x1b[30m";
        case Color::Red:     return "\x1b[31m";
        case Color::Green:   return "\x1b[32m";
        case Color::Yellow:  return "\x1b[33m";
        case Color::Blue:    return "\x1b[34m";
        case Color::Magenta: return "\x1b[35m";
        case Color::Cyan:    return "\x1b[36m";
        case Color::White:   return "\x1b[37m";
        case Color::Gray:    return "\x1b[90m";
    }
    return "\x1b[39m";
}

void appendUtf8(std::string& out, char32_t ch) {
    if (ch < 0x80) {
        out.push_back(static_cast<char>(ch));
    } else if (ch < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (ch >> 6)));
        out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
    } else if (ch < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (ch >> 12)));
        out.push_back(static_cast<char>(0x80 | ((ch >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (ch >> 18)));
        out.push_back(static_cast<char>(0x80 | ((ch >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((ch >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
    }
}

const char* symbolIcon(Symbol s) {
    switch (s) {
        case Symbol::Hidden:  return "  ";
        case Symbol::None:    return "..";
        case Symbol::Fungi:   return "\U0001F344";
        case Symbol::Plant:   return "\U0001F33F";
        case Symbol::Animal:  return "\U0001F98B";
        case Symbol::Insect:  return "\U0001F41B";
        case Symbol::Feather: return "\U0001F58B";
        case Symbol::Potion:  return "\U0001F9EA";
        case Symbol::Scroll:  return "\U0001F4DC";
    }
    return "??";
}

Color symbolColor(Symbol s) {
    switch (s) {
        case Symbol::Fungi:   return Color::Red;
        case Symbol::Plant:   return Color::Green;
        case Symbol::Animal:  return Color::Blue;
        case Symbol::Insect:  return Color::Magenta;
        case Symbol::Feather:
        case Symbol::Potion:
        case Symbol::Scroll:  return Color::Yellow;
        case Symbol::None:    return Color::Gray;
        case Symbol::Hidden:  return Color::Default;
    }
    return Color::Default;
}

Color kingdomColor(std::optional<Kingdom> kingdom) {
    return kingdom ? symbolColor(symbolOf(*kingdom)) : Color::White;
}

constexpr CornerPosition kCorners[4] = {
    CornerPosition::TopLeft, CornerPosition::TopRight,
    CornerPosition::BottomLeft, CornerPosition::BottomRight,
};

const char* kindName(CardKind kind) {
    switch (kind) {
        case CardKind::Resource: return "res";
        case CardKind::Gold:     return "gold";
        case CardKind::Starter:  return "start";
    }
    return "";
}

// Nine by three: an icon in each corner, pushed out to the edge of the card, the
// kingdom on the edges and the kind plus value in the middle. The body and the icons
// are two passes: a card's body is opaque, but a blank corner must not erase the icon
// printed on the card underneath it.
void drawCardBody(Canvas& canvas, int column, int row, const Card& card, Side side) {
    const Color kingdom = kingdomColor(card.getKingdom());

    // A card is opaque: it hides whatever was drawn under it, including frames.
    for (int r = 0; r < kCardHeight; ++r) {
        for (int c = 0; c < kCardWidth; ++c) {
            canvas.put(column + c, row + r, " ", Color::Default);
        }
    }

    // The outline is broken on purpose: one blank column between a corner and the
    // body, so a corner stays readable even when a neighbour sits right next to it.
    for (int c = kBarFirst; c <= kBarLast; ++c) {
        canvas.put(column + c, row, "\u2588", kingdom);
        canvas.put(column + c, row + kBottomRow, "\u2588", kingdom);
    }
    canvas.put(column, row + kMiddleRow, "\u2588", kingdom);
    canvas.put(column + kCardWidth - 1, row + kMiddleRow, "\u2588", kingdom);

    // Only the front carries a value; a card played face down scores nothing.
    if (side == Side::Front && card.getKind() != CardKind::Starter) {
        canvas.put(column + kValueColumn, row + kMiddleRow, std::to_string(card.getPoints()),
                   card.getKind() == CardKind::Gold ? Color::Yellow : Color::White);
    }
}

void drawCardIcons(Canvas& canvas, int column, int row, const Card& card, Side side) {
    const Color kingdom = kingdomColor(card.getKingdom());

    // The outer cell of a corner touches the edge, the inner one stays empty so
    // the icon never sits against the body of the card.
    struct Corner {
        CornerPosition position;
        int outer;
        int inner;
        int row;
    };
    const Corner corners[4] = {
        {kCorners[0], kCornerLeft, kCornerLeft + 1, 0},
        {kCorners[1], kCornerRight, kCornerRight - 1, 0},
        {kCorners[2], kCornerLeft, kCornerLeft + 1, kBottomRow},
        {kCorners[3], kCornerRight, kCornerRight - 1, kBottomRow},
    };
    for (const Corner& corner : corners) {
        const Symbol symbol = card.getCorner(side, corner.position);
        const int first = corner.outer < corner.inner ? corner.outer : corner.inner;
        if (symbol == Symbol::Hidden) {
            canvas.put(column + first, row + corner.row, "\u2588\u2588", kingdom);
        } else if (symbol != Symbol::None) {
            // An empty corner draws nothing, so a neighbour's icon underneath survives.
            canvas.put(column + corner.outer, row + corner.row, symbolIcon(symbol),
                       symbolColor(symbol));
        }
    }
}

void drawCard(Canvas& canvas, int column, int row, const Card& card, Side side) {
    drawCardBody(canvas, column, row, card, side);
    drawCardIcons(canvas, column, row, card, side);
}

void drawBox(Canvas& canvas, int column, int row, int width, int height, Color color) {
    for (int c = 0; c < width; ++c) {
        const char* top = c == 0 ? "\u250c" : (c == width - 1 ? "\u2510" : "\u2500");
        const char* bottom = c == 0 ? "\u2514" : (c == width - 1 ? "\u2518" : "\u2500");
        canvas.put(column + c, row, top, color);
        canvas.put(column + c, row + height - 1, bottom, color);
    }
    for (int r = 1; r < height - 1; ++r) {
        canvas.put(column, row + r, "\u2502", color);
        canvas.put(column + width - 1, row + r, "\u2502", color);
    }
}

void drawCardFrame(Canvas& canvas, int column, int row, int margin = kFrameMargin) {
    drawBox(canvas, column - margin, row - 1, kCardWidth + 2 * margin, kCardHeight + 2,
            Color::White);
}

void drawSlot(Canvas& canvas, int column, int row, int number, const Card& card, Side side,
              bool highlighted, Color numberColor) {
    canvas.put(column - kFrameMargin - 1, row + kBottomRow, std::to_string(number), numberColor);
    drawCard(canvas, column, row + kMiddleRow, card, side);
    if (highlighted) drawCardFrame(canvas, column, row + kMiddleRow);
}

struct Origin {
    int column = 0;
    int row = 0;
    int minX = 0;
    int minY = 0;
};

Origin boardOrigin(const Rect& area, const Game& game, const Session& session,
                   const Card* focused) {
    const Player& player =
        game.getPlayers()[static_cast<std::size_t>(session.getPlayerIndex())];
    const std::vector<PlacedCard>& cards = player.getBoard().getCards();

    int minX = 0;
    int maxX = 0;
    int minY = 0;
    int maxY = 0;
    Coordinate follow = cards.empty() ? Coordinate(0, 0) : cards.back().getPosition();
    for (const PlacedCard& placed : cards) {
        minX = std::min(minX, placed.getPosition().getX());
        maxX = std::max(maxX, placed.getPosition().getX());
        minY = std::min(minY, placed.getPosition().getY());
        maxY = std::max(maxY, placed.getPosition().getY());
        if (placed.getCard() == focused) follow = placed.getPosition();
    }
    if (session.getPhase() == Phase::Place) {
        follow = session.getCursor();
        minX = std::min(minX, session.getCursor().getX());
        maxX = std::max(maxX, session.getCursor().getX());
        minY = std::min(minY, session.getCursor().getY());
        maxY = std::max(maxY, session.getCursor().getY());
    }

    const int spanX = (maxX - minX) * kPitchX + kCardWidth;
    const int spanY = (maxY - minY) * kPitchY + kCardHeight;
    const int focusX = (follow.getX() - minX) * kPitchX + kCardWidth / 2;
    const int focusY = (follow.getY() - minY) * kPitchY + kCardHeight / 2;
    Origin origin;
    origin.column = area.getColumn() + (spanX <= area.getWidth()
        ? (area.getWidth() - spanX) / 2
        : -std::clamp(focusX - area.getWidth() / 2, 0, spanX - area.getWidth()));
    origin.row = area.getRow() + (spanY <= area.getHeight()
        ? (area.getHeight() - spanY) / 2
        : -std::clamp(focusY - area.getHeight() / 2, 0, spanY - area.getHeight()));
    origin.minX = minX;
    origin.minY = minY;
    return origin;
}

int boardColumn(const Origin& origin, Coordinate c) {
    return origin.column + (c.getX() - origin.minX) * kPitchX;
}

int boardRow(const Origin& origin, Coordinate c) {
    return origin.row + (c.getY() - origin.minY) * kPitchY;
}

void drawBoard(Canvas& canvas, const Rect& area, const Game& game, const Session& session,
               const Recommendation& hint) {
    const Player& player =
        game.getPlayers()[static_cast<std::size_t>(session.getPlayerIndex())];
    const Board& board = player.getBoard();
    const Card* focused = session.getFocusedCard(game);
    const Origin origin = boardOrigin(area, game, session, focused);
    canvas.setClip(area);

    for (Coordinate c : board.getFrontier()) {
        canvas.put(boardColumn(origin, c) + kValueColumn, boardRow(origin, c) + kMiddleRow,
                   "\u00b7", Color::Gray);
    }

    // The frame is drawn first and tight: the cards above it cover whatever it
    // would have cut into, so a neighbour never loses a cell to the selection.
    if (session.getPhase() == Phase::Observe) {
        for (const PlacedCard& placed : board.getCards()) {
            if (placed.getCard() != focused) continue;
            drawCardFrame(canvas, boardColumn(origin, placed.getPosition()),
                          boardRow(origin, placed.getPosition()), 1);
            break;
        }
    }

    // Two passes over the same placement order: every body first, then every icon, so
    // a card whose corner is empty lets the icon printed underneath stay visible while
    // the symbol still stops counting.
    for (const PlacedCard& placed : board.getCards()) {
        drawCardBody(canvas, boardColumn(origin, placed.getPosition()),
                     boardRow(origin, placed.getPosition()), *placed.getCard(), placed.getSide());
    }
    for (const PlacedCard& placed : board.getCards()) {
        drawCardIcons(canvas, boardColumn(origin, placed.getPosition()),
                      boardRow(origin, placed.getPosition()), *placed.getCard(), placed.getSide());
    }

    // Brackets around the middle cell: the only part of a card no neighbour can cover.
    if (hint.hasPlacement) {
        const int column = boardColumn(origin, hint.position) + kBarFirst;
        const int row = boardRow(origin, hint.position) + kMiddleRow;
        canvas.put(column, row, "[", Color::Yellow);
        canvas.put(column + 2, row, "]", Color::Yellow);
    }

    // The card itself goes last: seeing it on the board is the whole point of the preview.
    if (session.getPhase() == Phase::Place) {
        const Card* card = player.getHandCard(session.getHandIndex());
        if (card != nullptr) {
            const int column = boardColumn(origin, session.getCursor());
            const int row = boardRow(origin, session.getCursor());
            drawCard(canvas, column, row, *card, session.getSide());
            // Brackets say the card is not down yet; the value stays readable between them.
            canvas.put(column + kBarFirst, row + kMiddleRow, "[", Color::White);
            canvas.put(column + kBarFirst + 2, row + kMiddleRow, "]", Color::White);
        }
    }
    canvas.resetClip();
}

// The centre slot the player is drawing from, or -1 outside the draw phase.
int activeSource(const Session& session) {
    const int source = static_cast<int>(session.getDrawSource());
    return session.getPhase() == Phase::Draw && source < 4 ? source : -1;
}

void drawRow(Canvas& canvas, const Layout& layout, const Rect& area, const char* label,
             const Card* const* cards, int count, int active, Side side, const Card* focused,
             int hinted) {
    canvas.put(area.getColumn(), area.getRow() + kMiddleRow, label, Color::Gray);

    for (int i = 0; i < count; ++i) {
        if (cards[i] == nullptr) continue;
        const bool isActive = (i == active);
        const Color number = i == hinted ? Color::Yellow
                                        : (isActive ? Color::White : Color::Gray);
        drawSlot(canvas, layout.getSlotColumn(i), area.getRow(), i + 1, *cards[i],
                 isActive ? side : Side::Front, isActive || cards[i] == focused, number);
    }
}

// What the card face cannot show: the gold cost and the scoring rule.
const char* scoringText(GoldScoring scoring) {
    switch (scoring) {
        case GoldScoring::Fixed:            return "points";
        case GoldScoring::PerCoveredCorner: return "per covered corner";
        case GoldScoring::PerFeather:       return "per feather";
        case GoldScoring::PerPotion:        return "per potion";
        case GoldScoring::PerScroll:        return "per scroll";
    }
    return "";
}

// The lines that describe a card: what it is, what it costs, how it scores.
std::vector<std::string> factLines(const Card& card) {
    std::vector<std::string> lines;
    std::string title = kindName(card.getKind());
    const std::optional<Kingdom> kingdom = card.getKingdom();
    if (kingdom) title += std::string(" ") + std::string(toString(*kingdom));
    title += " " + std::to_string(card.getPoints()) + "pt";
    lines.push_back(title);

    if (card.getKind() == CardKind::Gold) {
        const GoldCard& gold = static_cast<const GoldCard&>(card);
        std::ostringstream cost;
        cost << "cost " << gold.getCost();
        lines.push_back(cost.str());
        lines.push_back(std::to_string(gold.getPoints()) + " "
                        + scoringText(gold.getScoring()));
    }
    return lines;
}

void drawSidePanel(Canvas& canvas, const Rect& area, const Game& game,
                   const Session& session) {
    const Player& player =
        game.getPlayers()[static_cast<std::size_t>(session.getPlayerIndex())];
    const int column = area.getColumn() + 1;

    drawBox(canvas, column, area.getRow(), kFactBoxWidth, kFactBoxHeight, Color::Gray);
    const Card* focused = session.getFocusedCard(game);
    if (focused != nullptr) {
        int line = area.getRow() + 1;
        for (const std::string& text : factLines(*focused)) {
            canvas.put(column + 1, line, text, line == area.getRow() + 1 ? Color::White
                                                                        : Color::Gray);
            ++line;
        }
    } else {
        const Objective* objective = session.getFocusedObjective(game);
        if (objective != nullptr) {
            canvas.put(column + 1, area.getRow() + 1, objective->getName(), Color::White);
            canvas.put(column + 1, area.getRow() + 2,
                       std::to_string(objective->getPoints()) + "pt", Color::Gray);
        }
    }

    int row = area.getRow() + kFactBoxHeight + 1;
    canvas.put(column, row, player.getName(), Color::White);
    canvas.put(column, row + 1, std::to_string(player.getScore()) + "pt", Color::White);
    canvas.put(column, row + 2,
               "deck " + std::to_string(game.getResourceDeck().getSize()) + " / "
                   + std::to_string(game.getGoldDeck().getSize()),
               Color::Gray);

    const char* phase = session.getPhase() == Phase::Place  ? "place"
                        : session.getPhase() == Phase::Draw ? "draw"
                                                            : "observe";
    canvas.put(column, row + 3, phase, Color::Cyan);
    row += 4;

    // What the player owns right now: the symbols still uncovered on the board. It is
    // read from the board instead of being accumulated, so placing a card or covering a
    // corner shows up in the frame drawn after the move.
    canvas.put(column, row, "symbols", Color::Gray);
    ++row;
    const SymbolCounts& owned = player.getBoard().getVisibleSymbols();
    for (int start = 1; start <= 5; start += 4) {
        const int last = start == 1 ? 4 : 7;
        int cell = column;
        for (int index = start; index <= last; ++index) {
            const Symbol symbol = static_cast<Symbol>(index);
            // Four cells per symbol: the glyph occupies two on most terminals, so the
            // count sits two cells right and the glyph keeps its tail.
            canvas.put(cell, row, symbolIcon(symbol), symbolColor(symbol));
            canvas.put(cell + 2, row, std::to_string(owned.getCount(symbol)), Color::White);
            cell += 4;
        }
        ++row;
    }
    if (const SoloOpponent* solo = game.getSoloOpponent()) {
        canvas.put(column, row, "tybor " + std::to_string(solo->getScore()) + "pt",
                   Color::White);
        std::string counts = "res";
        for (int kingdom = 1; kingdom <= 4; ++kingdom) {
            counts += ' ' + std::to_string(solo->getResourceCount(static_cast<Kingdom>(kingdom)));
        }
        canvas.put(column, row + 1, counts, Color::Gray);
        row += 3;
    }
    canvas.put(column, row, "objectives", Color::Gray);
    ++row;

    std::vector<const Objective*> objectives = game.getCommonObjectives();
    if (player.getSecretObjective() != nullptr) {
        objectives.push_back(player.getSecretObjective());
    }
    for (const Objective* objective : objectives) {
        if (objective == nullptr) continue;
        // An objective that names no item counts all of them, and items are yellow.
        const ObjectiveShape shape = shapeOf(*objective);
        const Symbol first = shape.first == Symbol::None ? Symbol::Feather : shape.first;
        const Symbol second = shape.second == Symbol::None ? first : shape.second;
        canvas.put(column, row, "\u2588", symbolColor(first));
        canvas.put(column + 1, row, "\u2588", symbolColor(second));
        canvas.put(column + 3, row, objective->getName(),
                   objective == player.getSecretObjective() ? Color::Yellow : Color::White);

        // What this objective pays right now over what it can pay: one number to read,
        // and a fixed column keeps the three of them aligned.
        const int settled = scoreObjective(*objective, player.getBoard());
        const int full = objective->getPoints();
        canvas.put(column + 22, row, std::to_string(settled) + "/" + std::to_string(full),
                   settled >= full ? Color::Yellow : Color::Gray);
        ++row;
    }
}

// Both overlays open the same way: a key hint on the first row, a title below the
// board. Returns the row the body starts on.
int drawOverlayTitle(Canvas& canvas, const Layout& layout, const std::string& hint,
                     const std::string& title) {
    canvas.put(0, 0, hint, Color::Gray);
    const int row = layout.getBoard().getRow() + 6;
    canvas.put(0, row, title, Color::White);
    return row + 2;
}

// The two secret objectives on offer; the player keeps one of them.
void drawChoice(Canvas& canvas, const Layout& layout, const Game& game) {
    const Player& chooser =
        game.getPlayers()[static_cast<std::size_t>(game.getSecretChooser())];

    int row = drawOverlayTitle(canvas, layout, "1 / 2: keep one secret objective   Q: quit",
                               chooser.getName() + ", choose one:");

    const std::vector<const Objective*>& options = chooser.getSecretOptions();
    for (int i = 0; i < static_cast<int>(options.size()); ++i) {
        const Objective& objective = *options[i];
        canvas.put(0, row, "  " + std::to_string(i + 1), Color::White);
        canvas.put(6, row, objective.getName(), Color::Yellow);
        canvas.put(6, row + 1, std::to_string(objective.getPoints()) + "pt", Color::Gray);
        row += 2;
    }
}

// Final scores, the opponent included.
void drawResult(Canvas& canvas, const Layout& layout, const Game& game) {
    int row = drawOverlayTitle(canvas, layout, "CODEX NATURALIS / RESULTS", "Final scores");

    for (const Player& player : game.getPlayers()) {
        canvas.put(0, row, player.getName(), Color::White);
        canvas.put(20, row, std::to_string(player.getScore()) + "pt", Color::Yellow);
        ++row;
    }
    if (const SoloOpponent* solo = game.getSoloOpponent()) {
        canvas.put(0, row, "tybor", Color::White);
        canvas.put(20, row, std::to_string(solo->getScore()) + "pt", Color::Yellow);
        ++row;
    }

    const auto names = game.getWinners();
    std::string winners;
    for (const std::string& name : names) {
        winners += ' ';
        winners += name;
    }
    const char* caption = names.size() == 1 ? "Winner:" : "Shared win:";
    canvas.put(0, row + 1, caption + winners, Color::Cyan);
}

}   // namespace

// layout

Rect::Rect(int column, int row, int width, int height)
    : column(column), row(row), width(width), height(height) {}

int Rect::getColumn() const { return column; }

int Rect::getRow() const { return row; }

int Rect::getWidth() const { return width; }

int Rect::getHeight() const { return height; }

// The board keeps the top left, the panel the top right, the centre and the hand
// the two rows underneath, and the message one row above the bottom edge.
Layout::Layout(int columns, int rows)
    : board(0, 1, columns - kPanelWidth, rows - 14),
      panel(columns - kPanelWidth, 1, kPanelWidth, rows - 14),
      centre(0, rows - 13, columns, 5),
      hand(0, rows - 8, columns, 5),
      messageRow(rows - 2) {}

const Rect& Layout::getBoard() const { return board; }

const Rect& Layout::getPanel() const { return panel; }

const Rect& Layout::getCentre() const { return centre; }

const Rect& Layout::getHand() const { return hand; }

int Layout::getMessageRow() const { return messageRow; }

int Layout::getSlotColumn(int index) const {
    return kFirstSlotColumn + index * kSlotPitch;
}

// canvas

Canvas::Canvas(int columns, int rows)
    : columns(columns),
      rows(rows),
      clip(0, 0, columns, rows),
      chars(static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows), U' '),
      colors(chars.size(), Color::Default) {}

int Canvas::getColumns() const { return columns; }

int Canvas::getRows() const { return rows; }

void Canvas::resize(int newColumns, int newRows) {
    if (newColumns == columns && newRows == rows) return;
    columns = newColumns;
    rows = newRows;
    resetClip();
    chars.assign(static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows), U' ');
    colors.assign(chars.size(), Color::Default);
}

void Canvas::clear() {
    std::fill(chars.begin(), chars.end(), U' ');
    std::fill(colors.begin(), colors.end(), Color::Default);
}

void Canvas::setClip(const Rect& area) { clip = area; }

void Canvas::resetClip() { clip = Rect(0, 0, columns, rows); }

void Canvas::put(int column, int row, std::string_view text, Color color) {
    if (row < 0 || row >= rows || row < clip.getRow() ||
        row >= clip.getRow() + clip.getHeight()) return;

    int c = column;
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        std::size_t length = 1;
        char32_t code = lead;
        if (lead >= 0xF0) {
            length = 4;
            code = lead & 0x07;
        } else if (lead >= 0xE0) {
            length = 3;
            code = lead & 0x0F;
        } else if (lead >= 0xC0) {
            length = 2;
            code = lead & 0x1F;
        }
        for (std::size_t k = 1; k < length && i + k < text.size(); ++k) {
            code = (code << 6) | (static_cast<unsigned char>(text[i + k]) & 0x3F);
        }
        i += length;

        if (c >= 0 && c < columns && c >= clip.getColumn() &&
            c < clip.getColumn() + clip.getWidth()) {
            const std::size_t index = static_cast<std::size_t>(row) * columns + c;
            chars[index] = code;
            colors[index] = color;
        }
        ++c;
    }
}

std::string Canvas::toAnsi(const Canvas& previous) const {
    const bool sameShape = previous.columns == columns && previous.rows == rows;
    std::string out;
    Color cursorColor = Color::Default;

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            const std::size_t index = static_cast<std::size_t>(row) * columns + column;
            if (sameShape && previous.chars[index] == chars[index]
                && previous.colors[index] == colors[index]) {
                continue;
            }
            // Every cell is placed by an absolute move. Tracking the cursor would be one
            // escape shorter, but a glyph the terminal draws wider than one cell would then
            // push the rest of the row, and the leftovers of the previous frame would stay.
            out += "\x1b[" + std::to_string(row + 1) + ';' + std::to_string(column + 1) + 'H';
            if (colors[index] != cursorColor) {
                out += ansiColor(colors[index]);
                cursorColor = colors[index];
            }
            appendUtf8(out, chars[index]);
        }
    }
    if (!out.empty()) out += "\x1b[0m";
    return out;
}

void Canvas::print(std::ostream& out) const {
    std::string line;
    for (int row = 0; row < rows; ++row) {
        line.clear();
        for (int column = 0; column < columns; ++column) {
            appendUtf8(line, chars[static_cast<std::size_t>(row) * columns + column]);
        }
        out << line << '\n';
    }
}

// terminal

Terminal::Terminal() : previous(0, 0) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    const HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    GetConsoleMode(handle, &mode);
    SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
}

Terminal::~Terminal() { restore(); }

int Terminal::getColumns() const {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        return info.srWindow.Right - info.srWindow.Left + 1;
    }
    return kCanvasWidth;
#else
    winsize size{};
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &size);
    return size.ws_col == 0 ? kCanvasWidth : size.ws_col;
#endif
}

int Terminal::getRows() const {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        return info.srWindow.Bottom - info.srWindow.Top + 1;
    }
    return kCanvasHeight;
#else
    winsize size{};
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &size);
    return size.ws_row == 0 ? kCanvasHeight : size.ws_row;
#endif
}

bool Terminal::isInteractive() const {
#ifdef _WIN32
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != 0;
#else
    return isatty(STDIN_FILENO) != 0;
#endif
}

char Terminal::readKey() {
    if (!isInteractive()) {
        const int key = std::cin.get();
        return key == EOF ? 0 : key == 'q' ? 'Q' : static_cast<char>(key);
    }
#ifdef _WIN32
    const int key = _getch();
    if (key == 0 || key == 224) {
        switch (_getch()) {
            case 72: return 'U';
            case 80: return 'D';
            case 75: return 'L';
            case 77: return 'R';
            default: return 0;
        }
    }
    return key == 'q' ? 'Q' : static_cast<char>(key);
#else
    struct RawInput {
        termios original{};
        bool changed = false;
        RawInput() {
            if (tcgetattr(STDIN_FILENO, &original) != 0) return;
            termios settings = original;
            settings.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
            settings.c_cc[VMIN] = 1;
            settings.c_cc[VTIME] = 0;
            changed = tcsetattr(STDIN_FILENO, TCSANOW, &settings) == 0;
        }
        ~RawInput() { if (changed) tcsetattr(STDIN_FILENO, TCSANOW, &original); }
    } raw;
    char key = 0;
    if (::read(STDIN_FILENO, &key, 1) != 1) return 0;
    if (key != '\x1b') return key == 'q' ? 'Q' : key;
    char rest[2] = {0, 0};
    if (::read(STDIN_FILENO, &rest[0], 1) != 1 || rest[0] != '[') return '\x1b';
    if (::read(STDIN_FILENO, &rest[1], 1) != 1) return '\x1b';
    switch (rest[1]) {
        case 'A': return 'U';
        case 'B': return 'D';
        case 'C': return 'R';
        case 'D': return 'L';
        default: return 0;
    }
#endif
}

void Terminal::draw(const Canvas& canvas) {
    // A resized canvas leaves the old frame on screen, so the first one after a
    // resize is painted over a cleared screen.
    if (canvas.getColumns() != previous.getColumns() || canvas.getRows() != previous.getRows()) {
        std::cout << "\x1b[2J";
    }
    std::cout << canvas.toAnsi(previous) << std::flush;
    previous = canvas;
}

void Terminal::restore() { std::cout << "\x1b[0m" << std::flush; }

// renderer

void renderMenu(Canvas& canvas, bool help) {
    canvas.clear();
    drawBox(canvas, 0, 0, 72, 18, Color::Green);
    canvas.put(3, 2, "C O D E X   N A T U R A L I S", Color::Yellow);
    canvas.put(3, 4, help ? "HOW TO PLAY" : "CHOOSE A GAME", Color::Green);
    canvas.put(3, 5, std::string(65, '-'), Color::Gray);
    if (help) {
        canvas.put(3, 7, "1/2   Choose one secret objective at the start.", Color::White);
        canvas.put(3, 8, "1-3   Select a card. Press r to flip it.", Color::White);
        canvas.put(3, 9, "Arrows move the cursor. Space confirms placement or draw.", Color::White);
        canvas.put(3, 10, "h toggles hints. w cancels placement. Q leaves a match.", Color::White);
        canvas.put(3, 12, "LAN: host shares their IPv4 address and TCP port.", Color::Cyan);
        canvas.put(3, 13, "Open another terminal and join via 127.0.0.1 for a demo.", Color::Cyan);
        canvas.put(3, 15, "Enter  Return to menu", Color::Yellow);
        return;
    }
    canvas.put(3, 7, "[1]  Solo expedition", Color::White);
    canvas.put(31, 7, "Play against Tybor", Color::Gray);
    canvas.put(3, 9, "[2-4]  Pass and play", Color::White);
    canvas.put(31, 9, "Share this keyboard", Color::Gray);
    canvas.put(3, 11, "[H]  Host a LAN room", Color::Cyan);
    canvas.put(31, 11, "2-4 players on the same network", Color::Gray);
    canvas.put(3, 13, "[J]  Join a LAN room", Color::Cyan);
    canvas.put(31, 13, "Connect by IPv4 address and port", Color::Gray);
    canvas.put(3, 15, "[?]  Help      [Q]  Quit", Color::Yellow);
}

void renderHandoff(const std::string& name, Canvas& canvas) {
    canvas.clear();
    drawBox(canvas, 3, 4, 66, 12, Color::Yellow);
    canvas.put(6, 6, "PASS AND PLAY / HANDOVER", Color::Yellow);
    canvas.put(6, 8, "Pass the keyboard to " + name + '.', Color::White);
    canvas.put(6, 11, "Enter or Space    Reveal your private view", Color::Cyan);
    canvas.put(6, 13, "Q                 Quit", Color::Gray);
}

void renderWaiting(const Game& game, int activeSeat, Canvas& canvas) {
    canvas.clear();
    drawBox(canvas, 3, 3, 69, 19, Color::Green);
    canvas.put(6, 5, "CODEX NATURALIS / LAN ROOM", Color::Green);
    const auto& players = game.getPlayers();
    const std::string& name = players[static_cast<std::size_t>(activeSeat)].getName();
    canvas.put(6, 7, "WAITING FOR " + name, Color::Yellow);
    canvas.put(6, 9, game.getSecretChooser() >= 0 ? "Choosing a secret objective"
               : "Turn " + std::to_string(game.getTurnIndex() + 1), Color::Gray);
    for (std::size_t seat = 0; seat < players.size(); ++seat) {
        const auto& player = players[seat];
        const int row = 12 + static_cast<int>(seat);
        canvas.put(6, row, player.getName(), Color::White);
        canvas.put(32, row, std::to_string(player.getScore()) + " pt", Color::Cyan);
    }
    canvas.put(6, 19, "Your private view opens automatically when it is your turn.", Color::Gray);
}

std::string_view phaseControls(const Game& game, const Session& session) {
    if (game.isFinished()) return "Q exit results";
    if (game.getSecretChooser() >= 0) return "1 or 2 choose your secret objective   Q quit";
    switch (session.getPhase()) {
        case Phase::Observe: return "Arrows inspect   1-3 select   r flip   h hint   Q quit";
        case Phase::Place: return "Arrows move   Space place   r flip   w cancel   Q quit";
        case Phase::Draw: return "1-6 or arrows select a source   Space draw   Q quit";
    }
    return {};
}

void render(const Game& game, const Session& session, Canvas& canvas) {
    canvas.clear();
    const Layout layout(canvas.getColumns(), canvas.getRows());

    if (game.getSecretChooser() >= 0) {
        drawChoice(canvas, layout, game);
        return;
    }
    if (game.isFinished()) {
        drawResult(canvas, layout, game);
        return;
    }

    const Player& player =
        game.getPlayers()[static_cast<std::size_t>(session.getPlayerIndex())];
    // One highlight per phase: the observe cursor, or the slot the player is acting on.
    const bool observing = session.getPhase() == Phase::Observe;
    const Card* focused = observing ? session.getFocusedCard(game) : nullptr;

    // The hint is advice for the untouched turn; once a card is being placed the
    // cursor is the only marker on the board.
    Recommendation hint;
    if (session.getHint() && session.getPhase() != Phase::Place) {
        hint = recommend(game, session.getPlayerIndex());
    }
    const int hintedHand = hint.hasPlacement ? hint.handIndex : -1;
    const int hintedSlot = hint.hasPlacement || session.getPhase() != Phase::Draw
                               ? -1
                               : static_cast<int>(hint.source);

    const char* phase = session.getPhase() == Phase::Place ? "PLACE"
        : session.getPhase() == Phase::Draw ? "DRAW" : "OBSERVE";
    canvas.put(0, 0, "CODEX NATURALIS  /  Turn " + std::to_string(game.getTurnIndex() + 1)
               + "  /  " + player.getName() + "  /  " + phase, Color::Cyan);
    drawBoard(canvas, layout.getBoard(), game, session, hint);
    drawRow(canvas, layout, layout.getCentre(), "centre", game.getCentre().data(), 4,
            activeSource(session), Side::Front, focused,
            session.getPhase() == Phase::Draw ? hintedSlot : -1);
    // The hand shows the side the player would place with, so flipping is visible there too.
    int handActive = observing ? -1 : session.getHandIndex();
    if (observing) {
        for (int i = 0; i < player.getHandSize(); ++i) {
            if (player.getHandCard(i) == focused) handActive = i;
        }
    }
    drawRow(canvas, layout, layout.getHand(), "hand", player.getHand().data(),
            player.getHandSize(), handActive, session.getSide(), focused, hintedHand);
    drawSidePanel(canvas, layout.getPanel(), game, session);
}

}   // namespace codex
