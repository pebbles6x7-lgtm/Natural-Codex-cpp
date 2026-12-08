import io
import sys

ROOT = sys.argv[1]
path = ROOT + r"\skeleton\src\view.cpp"
text = io.open(path, encoding="utf-8", newline="").read()

anchor = """    const char* phase = session.getPhase() == Phase::Place  ? "place"
                        : session.getPhase() == Phase::Draw ? "draw"
                                                            : "observe";
    canvas.put(column, row + 3, phase, Color::Cyan);
    row += 4;
"""
assert anchor in text, "phase block"

addition = anchor + """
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
            canvas.put(cell, row, symbolIcon(symbol), symbolColor(symbol));
            canvas.put(cell + 1, row, std::to_string(owned.get(symbol)), Color::White);
            cell += 3;
        }
        ++row;
    }
"""

io.open(path, "w", encoding="utf-8", newline="").write(text.replace(anchor, addition, 1))
print("patched", path)
