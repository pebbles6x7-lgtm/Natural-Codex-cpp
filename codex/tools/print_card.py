import json
import sys

sys.stdout.reconfigure(encoding="utf-8")

W, H = 4, 2
CW, CH = 3 * W, 3 * H

SHORT = {
    "null": "  ",
    "EmptyCorner": "··",
    "Fungi": "Fu",
    "Plant": "Pl",
    "Animal": "An",
    "Insect": "In",
    "Feather": "Fe",
    "Potion": "Po",
    "Scroll": "Sc",
}

d = json.load(open("assets/data.json", encoding="utf-8"))
by_id = {}
for key in ("ResourceCards", "GoldCards", "StarterCards"):
    for c in d[key]["list"]:
        by_id[c["Id"]] = c


def blank(cols, rows):
    return [[" "] * cols for _ in range(rows)]


def put(g, row, col, text):
    for i, ch in enumerate(text):
        r, c = row, col + i
        if 0 <= r < len(g) and 0 <= c < len(g[0]):
            g[r][c] = ch


def paint(g, row, col, card, side, points):
    # 先把整块 3x3 格清空，模拟不透明卡面
    for r in range(row, row + CH):
        for c in range(col, col + CW):
            put(g, r, c, " ")

    s = card[side]
    put(g, row, col, SHORT[s["UpperLeftCorner"]])
    put(g, row, col + CW - 2, SHORT[s["UpperRightCorner"]])
    put(g, row + CH - 2, col, SHORT[s["BottomLeftCorner"]])
    put(g, row + CH - 2, col + CW - 2, SHORT[s["BottomRightCorner"]])

    put(g, row + 2, col + W, str(points))
    perm = s.get("PermanentResource")
    if isinstance(perm, list) and perm:
        put(g, row + 3, col + W, "".join(SHORT[p] for p in perm))
    elif s.get("PermanentResources") == 1 or (side == "BackSide" and card.get("Kingdom")):
        put(g, row + 3, col + W, SHORT[card["Kingdom"]])


def show(g, title):
    print(title)
    print("+" + "-" * len(g[0]) + "+")
    for line in g:
        print("|" + "".join(line) + "|")
    print("+" + "-" * len(g[0]) + "+")
    print()


def one(card, side, title):
    g = blank(CW, CH)
    paint(g, 0, 0, card, side, card.get("Points", 0))
    show(g, title)


one(by_id[5], "FrontSide", "5 号资源卡 正面  角: 隐/Fe/Pl/Fu")
one(by_id[41], "FrontSide", "41 号金卡 正面  角: 隐/空/空/Fe")
one(by_id[41], "BackSide", "41 号金卡 背面  四角空，永久 Fu")

g = blank(CW + 2 * W, CH + 2 * H)
paint(g, 0, 0, by_id[5], "FrontSide", 0)
paint(g, 2 * H, 2 * W, by_id[41], "FrontSide", 1)
show(g, "5 号在 (0,0)，41 号在 (1,1)：重叠格只显示上层的角")

# 四面包围：中心留空
g = blank(CW + 4 * W, CH + 4 * H)
for (x, y) in [(-1, -1), (1, -1), (-1, 1), (1, 1)]:
    paint(g, (y + 1) * 2 * H, (x + 1) * 2 * W, by_id[5], "FrontSide", 0)
show(g, "四张牌围住 (0,0)，中心的 4x2 格是空的")
