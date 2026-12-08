import io

ROOT = r"C:\Users\yinshi\Desktop\LO02Projet\codex"


def load(name):
    return io.open(ROOT + "\\" + name, encoding="utf-8", newline="").read()


def save(name, text):
    io.open(ROOT + "\\" + name, "w", encoding="utf-8", newline="").write(text)


def sub(text, old, new, label):
    assert old in text, label
    return text.replace(old, new, 1)


# ------------------------------------------------------------------ DESIGN.md
text = load("docs/DESIGN.md")
new_sections = """### 7.8 面板上的符号计数

玩家拥有的符号就是棋盘上仍可见的符号：`Board::visible` 在落子时加上新牌露出的角、减去被压住的邻居角，面板每次重画直接读它，因此落子后的下一帧自然是新数，不需要缓存也不需要回合钩子。

```cpp
const SymbolCounts& owned = player.getBoard().getVisibleSymbols();
canvas.put(cell, row, symbolIcon(symbol), symbolColor(symbol));
canvas.put(cell + 1, row, std::to_string(owned.getCount(symbol)), Color::White);
```

### 7.9 三个非对局画面

开局、换人和等待各有一帧，与对局帧共用同一个 `Canvas`：`renderMenu` 画主菜单，`renderHandoff` 提示把键盘交给下一位，`renderWaiting` 在对局尚未开始时说明在等谁。三帧都用 `setClip` 限定在框内，越界字符不落到框外。

```cpp
void renderMenu(Canvas& canvas, bool help = false);
void renderHandoff(const std::string& name, Canvas& canvas);
void renderWaiting(const Game& game, int activeSeat, Canvas& canvas);
std::string_view phaseControls(const Game& game, const Session& session);
```

### 7.10 扩展"""
text = sub(text, "### 7.8 扩展", new_sections, "DESIGN 7.8")
save("docs/DESIGN.md", text)

# ------------------------------------------------------------------ CLASS_DESIGN.md
text = load("docs/CLASS_DESIGN.md")
text = sub(text, "    void clear();", """    void clear();
    void setClip(const Rect& area);   // 越界字符不落到框外
    void resetClip();""", "CLASS canvas")
text = sub(text, "    explicit Recorder(std::uint32_t seed);",
           "    explicit Recorder(std::uint32_t seed, std::vector<std::string> players = {});",
           "CLASS recorder")
save("docs/CLASS_DESIGN.md", text)

# ------------------------------------------------------------------ README.md
readme = io.open(r"C:\Users\yinshi\Desktop\LO02Projet\README.md", encoding="utf-8", newline="").read()
if "host" not in readme:
    readme += """
## Modes

```
codex.exe            start menu: solo, 2-4 pass and play, LAN host, LAN join
codex.exe solo       straight into a solo game against Tybor
codex.exe multi N    pass and play with N seats
codex.exe host N IP  host a LAN room
codex.exe join IP    join a LAN room
codex.exe dump       play one game with a fixed policy and write replay.txt
codex.exe replay     rebuild the game from replay.txt
codex.exe frame      render one frame to stdout, for screenshots and layout checks
```
"""
    io.open(r"C:\Users\yinshi\Desktop\LO02Projet\README.md", "w", encoding="utf-8", newline="").write(readme)

print("ok")
