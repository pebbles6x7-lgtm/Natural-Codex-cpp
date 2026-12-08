import io

ROOT = r"C:\Users\yinshi\Desktop\LO02Projet\codex"
path = ROOT + r"\docs\DESIGN.md"
text = io.open(path, encoding="utf-8", newline="").read()

old = """### 7.4 面板上的目标进度

侧栏里每张目标卡的右侧有一条四格进度条，数值来自 `objectiveProgress`：已经结算的分加上"还差一张"的信用，再除以该卡的点数。四格等于四分之一，足够分辨"还没开始"和"快成了"，又不与卡名争宽度。

```cpp
const double ratio = objectiveProgress(game, index, *objective) / objective->getPoints();
const int filled = static_cast<int>(ratio * 4.0 + 0.5);
std::string bar;
for (int cell = 0; cell < 4; ++cell) bar += cell < filled ? "\\u2588" : "\\u2591";
canvas.put(column + 21, row, bar, filled == 4 ? Color::Yellow : Color::Gray);
```
"""

new = """### 7.4 面板上的目标得分

侧栏里每张目标卡的右侧写 `已得/满分`，例如 `2/3`：一个数读完，不需要图例，也不与卡名争宽度。已得分来自 `scoreObjective`，与终局结算用的是同一个函数。

```cpp
const int settled = scoreObjective(*objective, player.getBoard());
canvas.put(column + 22, row, std::to_string(settled) + "/" + std::to_string(full),
           settled >= full ? Color::Yellow : Color::Gray);
```
"""

assert old in text, "objective block"
text = text.replace(old, new, 1)

old_symbols = "侧栏的 `symbols` 一栏给出当前玩家拥有的符号，两行：四个界一行，三个物件一行。它读的是 `Board` 的可见符号计数，落子与覆盖在下一帧就体现出来，不需要另外累计。"
new_symbols = "侧栏的 `symbols` 一栏给出当前玩家拥有的符号，两行：四个界一行，三个物件一行。每组占四格——图标、空、数字、空，因为终端里一个图标通常占两格，数字压在它尾巴上字就没了。数值读的是 `Board` 的可见符号计数，落子与覆盖在下一帧就体现出来，不需要另外累计。"
assert old_symbols in text
text = text.replace(old_symbols, new_symbols, 1)

io.open(path, "w", encoding="utf-8", newline="").write(text)
print("ok")
