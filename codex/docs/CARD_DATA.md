# Codex Naturalis — Card Data Appendix

Generated from `codex-naturalis-main/src/main/resources/data.json` (third-party dataset).

## Legend

| Symbol | Meaning |
|---|---|
| `Fu` `Pl` `An` `In` | Fungi / Plant / Animal / Insect kingdom resource |
| `Fe` `Po` `Sc` | Feather / Potion / Scroll object |
| `·` | visible but empty corner (`EmptyCorner`) |
| `x` | hidden corner, no playable corner (`"null"`) |

Corner order in every table: **UL, UR, BL, BR**.

## 1. Resource cards (40)

| Id | Kingdom | Pts | UL | UR | BL | BR | Back permanent |
|---|---|---|---|---|---|---|---|
| 1 | Fungi | 0 | Fu | · | Fu | x | 1 |
| 2 | Fungi | 0 | Fu | Fu | x | · | 1 |
| 3 | Fungi | 0 | · | x | Fu | Fu | 1 |
| 4 | Fungi | 0 | x | Fu | · | Fu | 1 |
| 5 | Fungi | 0 | x | Fe | Pl | Fu | 1 |
| 6 | Fungi | 0 | Po | Fu | x | An | 1 |
| 7 | Fungi | 0 | Fu | In | Sc | · | 1 |
| 8 | Fungi | 1 | · | Fu | · | x | 1 |
| 9 | Fungi | 1 | Fu | x | · | · | 1 |
| 10 | Fungi | 1 | x | · | Fu | · | 1 |
| 11 | Plant | 0 | Pl | · | Pl | x | 1 |
| 12 | Plant | 0 | Pl | Pl | x | · | 1 |
| 13 | Plant | 0 | · | x | Pl | Pl | 1 |
| 14 | Plant | 0 | x | Pl | · | Pl | 1 |
| 15 | Plant | 0 | x | In | Fe | Pl | 1 |
| 16 | Plant | 0 | Fu | Pl | x | Po | 1 |
| 17 | Plant | 0 | Sc | x | Pl | An | 1 |
| 18 | Plant | 1 | · | · | Pl | x | 1 |
| 19 | Plant | 1 | · | · | x | Pl | 1 |
| 20 | Plant | 1 | x | Pl | · | · | 1 |
| 21 | Animal | 0 | An | An | · | x | 1 |
| 22 | Animal | 0 | x | · | An | An | 1 |
| 23 | Animal | 0 | An | x | An | · | 1 |
| 24 | Animal | 0 | · | An | x | An | 1 |
| 25 | Animal | 0 | x | In | Po | An | 1 |
| 26 | Animal | 0 | Pl | An | x | Sc | 1 |
| 27 | Animal | 0 | Fe | x | An | Fu | 1 |
| 28 | Animal | 1 | x | · | An | · | 1 |
| 29 | Animal | 1 | · | x | · | An | 1 |
| 30 | Animal | 1 | · | An | · | x | 1 |
| 31 | Insect | 0 | In | In | · | x | 1 |
| 32 | Insect | 0 | x | · | In | In | 1 |
| 33 | Insect | 0 | In | x | In | · | 1 |
| 34 | Insect | 0 | · | In | x | In | 1 |
| 35 | Insect | 0 | x | Fe | An | In | 1 |
| 36 | Insect | 0 | Sc | In | x | Fu | 1 |
| 37 | Insect | 0 | In | Pl | Po | x | 1 |
| 38 | Insect | 1 | In | x | · | · | 1 |
| 39 | Insect | 1 | · | · | x | In | 1 |
| 40 | Insect | 1 | x | In | · | · | 1 |

## 2. Gold cards (40)

Cost columns are the kingdom resources required to play the card front side up.

| Id | Kingdom | Pts | Condition | Fu | Pl | An | In | UL | UR | BL | BR |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 41 | Fungi | 1 | forEachFeather | 2 | 0 | 1 | 0 | x | · | · | Fe |
| 42 | Fungi | 1 | forEachPotion | 2 | 1 | 0 | 0 | · | Po | x | · |
| 43 | Fungi | 1 | forEachScroll | 2 | 0 | 0 | 1 | Sc | · | · | x |
| 44 | Fungi | 2 | forEachCorner | 3 | 0 | 1 | 0 | · | · | x | · |
| 45 | Fungi | 2 | forEachCorner | 3 | 1 | 0 | 0 | · | · | · | x |
| 46 | Fungi | 2 | forEachCorner | 3 | 0 | 0 | 1 | · | x | · | · |
| 47 | Fungi | 3 | fixed | 3 | 0 | 0 | 0 | · | x | Po | x |
| 48 | Fungi | 3 | fixed | 3 | 0 | 0 | 0 | Fe | · | x | x |
| 49 | Fungi | 3 | fixed | 3 | 0 | 0 | 0 | x | Sc | x | · |
| 50 | Fungi | 5 | fixed | 5 | 0 | 0 | 0 | · | x | · | x |
| 51 | Plant | 1 | forEachFeather | 0 | 2 | 0 | 1 | Fe | · | · | x |
| 52 | Plant | 1 | forEachScroll | 1 | 2 | 0 | 0 | · | Sc | x | · |
| 53 | Plant | 1 | forEachPotion | 0 | 2 | 1 | 0 | · | x | Po | · |
| 54 | Plant | 2 | forEachCorner | 0 | 3 | 0 | 1 | x | · | · | · |
| 55 | Plant | 2 | forEachCorner | 0 | 3 | 1 | 0 | · | · | · | x |
| 56 | Plant | 2 | forEachCorner | 1 | 3 | 0 | 0 | · | x | · | · |
| 57 | Plant | 3 | fixed | 0 | 3 | 0 | 0 | · | x | Fe | x |
| 58 | Plant | 3 | fixed | 0 | 3 | 0 | 0 | Sc | · | x | x |
| 59 | Plant | 3 | fixed | 0 | 3 | 0 | 0 | x | Po | x | · |
| 60 | Plant | 5 | fixed | 0 | 5 | 0 | 0 | · | · | x | x |
| 61 | Animal | 1 | forEachPotion | 0 | 0 | 2 | 1 | Po | · | · | x |
| 62 | Animal | 1 | forEachScroll | 0 | 1 | 2 | 0 | x | · | · | Sc |
| 63 | Animal | 1 | forEachFeather | 1 | 0 | 2 | 0 | · | x | Fe | · |
| 64 | Animal | 2 | forEachCorner | 0 | 0 | 3 | 1 | · | · | x | · |
| 65 | Animal | 2 | forEachCorner | 1 | 0 | 3 | 0 | · | x | · | · |
| 66 | Animal | 2 | forEachCorner | 0 | 1 | 3 | 0 | x | · | · | · |
| 67 | Animal | 3 | fixed | 0 | 0 | 3 | 0 | · | x | Sc | x |
| 68 | Animal | 3 | fixed | 0 | 0 | 3 | 0 | · | Po | x | x |
| 69 | Animal | 3 | fixed | 0 | 0 | 3 | 0 | x | · | x | Fe |
| 70 | Animal | 5 | forEachPotion | 0 | 0 | 5 | 0 | x | · | x | · |
| 71 | Insect | 1 | forEachFeather | 0 | 1 | 0 | 2 | · | Fe | x | · |
| 72 | Insect | 1 | forEachScroll | 0 | 0 | 1 | 2 | · | x | Sc | · |
| 73 | Insect | 1 | forEachPotion | 1 | 0 | 0 | 2 | x | · | · | Po |
| 74 | Insect | 2 | forEachCorner | 0 | 0 | 1 | 3 | · | · | x | · |
| 75 | Insect | 2 | forEachCorner | 0 | 1 | 0 | 3 | · | · | · | x |
| 76 | Insect | 2 | forEachCorner | 1 | 0 | 0 | 3 | · | x | · | · |
| 77 | Insect | 3 | fixed | 0 | 0 | 0 | 3 | Po | x | · | x |
| 78 | Insect | 3 | fixed | 0 | 0 | 0 | 3 | · | Sc | x | x |
| 79 | Insect | 3 | fixed | 0 | 0 | 0 | 3 | x | x | Fe | · |
| 80 | Insect | 5 | fixed | 0 | 0 | 0 | 5 | · | · | x | x |

## 3. Starter cards (6)

| Id | Front permanents | Front UL | UR | BL | BR | Back UL | UR | BL | BR |
|---|---|---|---|---|---|---|---|---|---|
| 81 | Insect | · | Pl | In | · | Fu | Pl | In | An |
| 82 | Fungi | An | · | · | Fu | Pl | An | Fu | In |
| 83 | Plant, Fungi | · | · | · | · | In | An | Fu | Pl |
| 84 | Animal, Insect | · | · | · | · | Pl | In | An | Fu |
| 85 | Animal, Insect, Plant | · | · | x | x | In | Fu | Pl | An |
| 86 | Plant, Animal, Fungi | · | · | x | x | Fu | An | Pl | In |

## 4. Objective cards (16)

| Id | Points | Family | Primary | Secondary | Direction | Name |
|---|---|---|---|---|---|---|
| 87 | 2 | diagonal | Fungi | — | bottomLeftToTopRight | Diagonal Red! |
| 88 | 2 | diagonal | Plant | — | topLeftToBottomRight | Diagonal Green! |
| 89 | 2 | diagonal | Animal | — | bottomLeftToTopRight | Diagonal Blue! |
| 90 | 2 | diagonal | Insect | — | topLeftToBottomRight | Diagonal Purple! |
| 91 | 3 | L-shape | Fungi | Plant | bottomRightCorner | L-Shaped Red! |
| 92 | 3 | L-shape | Plant | Insect | bottomLeftCorner | L-Shaped Green! |
| 93 | 3 | L-shape | Animal | Fungi | topRightCorner | L-Shaped Blue! |
| 94 | 3 | L-shape | Insect | Animal | topLeftCorner | L-Shaped Purple! |
| 95 | 2 | kingdom collector | Fungi | — | — | Fungi Collector! |
| 96 | 2 | kingdom collector | Plant | — | — | Plant Collector! |
| 97 | 2 | kingdom collector | Animal | — | — | Animal Collector! |
| 98 | 2 | kingdom collector | Insect | — | — | Insect Collector! |
| 99 | 3 | 3 different objects | — | — | — | Item Collector! |
| 100 | 2 | paired objects | — | — | — | Scroll Collector! |
| 101 | 2 | paired objects | — | — | — | Potion Collector! |
| 102 | 2 | paired objects | — | — | — | Feather Collector! |
