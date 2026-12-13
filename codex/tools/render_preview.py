import json
import sys

from PIL import Image, ImageDraw, ImageFont

sys.stdout.reconfigure(encoding="utf-8")

# 3x3 的逻辑格不等于三等分。
# 角格小，中格大，这样两张牌的叠压区域接近实体卡的比例。
C = 30          # 角格边长
M = 70          # 中格边长
CARD = 2 * C + M
PITCH = C + M   # 相邻牌中心间距 = 角格 + 中格

KINGDOM_FILL = {
    "Fungi": (198, 68, 62),
    "Plant": (58, 140, 78),
    "Animal": (58, 108, 190),
    "Insect": (140, 76, 158),
}
OBJECT_FILL = (214, 162, 26)

LABEL = {
    "EmptyCorner": "·",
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

placements = [
    (0, 0, 83, "FrontSide"),
    (1, -1, 5, "FrontSide"),
    (-1, -1, 41, "FrontSide"),
    (1, 1, 20, "FrontSide"),
    (-1, 1, 44, "FrontSide"),
]

minx = min(x for x, _, _, _ in placements)
maxx = max(x for x, _, _, _ in placements)
miny = min(y for _, y, _, _ in placements)
maxy = max(y for _, y, _, _ in placements)

PAD = 60
img_w = (maxx - minx) * PITCH + CARD + 2 * PAD
img_h = (maxy - miny) * PITCH + CARD + 2 * PAD + 20
img = Image.new("RGB", (img_w, img_h), (22, 22, 26))
draw = ImageDraw.Draw(img)

try:
    font = ImageFont.truetype("arial.ttf", 15)
    font_small = ImageFont.truetype("arial.ttf", 12)
except OSError:
    font = font_small = ImageFont.load_default()


def origin(x, y):
    return PAD + (x - minx) * PITCH, PAD + 20 + (y - miny) * PITCH


def centered(text, cx, cy, f, fill):
    box = draw.textbbox((0, 0), text, font=f)
    draw.text((cx - (box[2] - box[0]) / 2, cy - (box[3] - box[1]) / 2 - 2), text, fill=fill, font=f)


for x, y, cid, side in placements:
    card = by_id[cid]
    s = card[side]
    ox, oy = origin(x, y)

    draw.rounded_rectangle([ox, oy, ox + CARD, oy + CARD], radius=10,
                           fill=KINGDOM_FILL.get(card.get("Kingdom", ""), (95, 95, 100)),
                           outline=(18, 18, 20), width=2)

    spots = [
        (s["UpperLeftCorner"], C / 2, C / 2),
        (s["UpperRightCorner"], CARD - C / 2, C / 2),
        (s["BottomLeftCorner"], C / 2, CARD - C / 2),
        (s["BottomRightCorner"], CARD - C / 2, CARD - C / 2),
    ]
    for name, px, py in spots:
        if name == "null":
            continue
        if name == "EmptyCorner":
            draw.ellipse([ox + px - 11, oy + py - 11, ox + px + 11, oy + py + 11],
                         outline=(235, 232, 222), width=1)
            continue
        fill = KINGDOM_FILL.get(name, OBJECT_FILL)
        draw.ellipse([ox + px - 13, oy + py - 13, ox + px + 13, oy + py + 13],
                     fill=(242, 238, 228), outline=(28, 28, 30))
        centered(LABEL[name], ox + px, oy + py, font_small, (28, 28, 30))

    centered(str(card.get("Points", 0)), ox + CARD / 2, oy + CARD / 2 - 8, font, (250, 248, 240))

    perm = s.get("PermanentResource")
    txt = ""
    if isinstance(perm, list) and perm:
        txt = " ".join(LABEL[p] for p in perm)
    elif side == "BackSide" and card.get("Kingdom"):
        txt = LABEL[card["Kingdom"]]
    if txt:
        centered(txt, ox + CARD / 2, oy + CARD / 2 + 12, font_small, (250, 248, 240))

    # 坐标写在牌的上方
    centered(f"({x},{y})", ox + CARD / 2, oy - 12, font_small, (200, 200, 210))

img.save("docs/render_preview.png")
print("saved", img.size, "card", CARD, "pitch", PITCH, "overlap", C)
