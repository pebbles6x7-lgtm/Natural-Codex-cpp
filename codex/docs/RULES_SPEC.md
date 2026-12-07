# Codex Naturalis — Rules Specification

**Project:** LO02 – Printemps A026 – Projet Codex Naturalis
**Document purpose:** implementation-grade restatement of the rules, written so that the C++ model,
the console view and the test suite can be derived directly from it. This document is also
reusable (translated/trimmed) for the "functionality synthesis" and "architecture" chapters of the
final report.

**Status:** 1.0 — derived from the official rulebooks, not from any existing implementation.

**Sources**

| # | Source | Used for |
|---|--------|----------|
| S1 | Official rulebook, Pandasaurus/Bombyx 2024, `314503_rules.pdf` (EN) | base game, 2–4 players |
| S2 | Official rulebook, Bombyx, `CODEX_Rulebook_SD_FR.pdf` (FR) | cross-check of S1 |
| S3 | Official solo variant, Bombyx, `CODEX_variante_FR.pdf` (FR) | 1-player mode vs Tybor Kwelein |
| S4 | BGA rules summary (EN + FR) | wording cross-check, tie-break |
| S5 | `codex-naturalis-main/src/main/resources/data.json` | card data (third-party, **to be verified**, see §12) |

> The card *data* in S5 is a reverse-engineered dataset from a third-party project, not an official
> data file. It is complete and self-consistent in shape, but it contains at least one provable
> error and several unverifiable values (see §12.4). It is a good starting point, not a reference.

**Conventions**

- `[DECISION]` = a point the rulebook leaves implicit; the chosen interpretation is stated and justified.
- `[VERIFY]` = a point where the third-party data or an existing implementation disagrees with the
  rulebook, or that must be confirmed with the teaching staff.
- Coordinates are `(x, y)`, `x` growing right, `y` growing **down**.
- "Symbol" = anything printed in a corner (a kingdom resource or an object) or a permanent resource
  in the centre of a card.
- "Kingdom" ∈ {Fungi, Plant, Animal, Insect}. "Object" ∈ {Feather, Potion, Scroll}.

---

## 1. Components

| Component | Count | Notes |
|---|---|---|
| Resource cards | 40 | 10 per kingdom, **double-sided** |
| Gold cards | 40 | 10 per kingdom, **double-sided** |
| Starter cards | 6 | double-sided, one per player |
| Objective cards | 16 | single-sided in play, drawn from one deck |
| Tokens | 9 | 2 red, 2 blue, 2 green, 2 yellow, **1 black** (first player) |
| Score track | 1 | cells 0…29 |

### 1.1 Card anatomy

Every resource/gold/starter card has two sides, *front* and *back*.

- **Front**: 4 corners, each of which is either
  - a **visible corner** holding a kingdom symbol, an object symbol, or nothing (`EmptyCorner`), or
  - a **hidden corner** (no playable corner at all — the illustration runs over it; `null` in the
    data file).
  Gold cards additionally carry, in their middle band: a point value, a resource requirement, and
  (for some) a scoring condition.
- **Back**: always 4 visible, symbol-less corners, **plus exactly 1 permanent resource** in the
  centre. This permanent resource can never be covered and always counts.
- **Starter card fronts**: 1 to 5 permanent resources in the middle, plus 4 corners (some hidden).
  Starter card backs: 4 visible corners and no permanent resource.

A card, once placed, is never flipped again. The side chosen at placement time is final.

### 1.2 Symbols and visibility

A symbol **counts** iff it is currently visible, i.e. it is printed on a card that is in a play area
and it is not covered by another card. Covered corners keep existing physically but stop counting.
Permanent resources count always, from the moment the card is placed.

The **visible inventory** of a player is therefore the multiset of all visible symbols on their
cards. It is recomputed (or incrementally maintained) after every placement.

---

## 2. Setup — 2 to 4 players

The implementation also deals one spirit card to each player at setup; it is a
project variant of the optional rule the brief allows, described in §15.

1. Place the score track in the middle of the table.
2. Shuffle the 40 resource cards into a face-down **resource deck**; reveal the top **2** cards
   face-up. Same for the 40 gold cards (a **gold deck**, 2 face-up cards).
3. Each player takes one **random starter card**, chooses which side is up, and places it in front
   of them at their play-area origin. They take a colour and put one token on the starter card and
   the other on cell **0** of the score track.
4. Each player draws **2 resource cards + 1 gold card** as their starting hand (hand size 3).
5. Shuffle the 16 objective cards into a face-down **objective deck**. Reveal the top **2**: these
   are the **common objectives**, scored by every player at the end of the game.
6. Deal **2 objective cards** to each player. Each keeps **1** as their **secret objective**; the
   other goes to the **bottom** of the objective deck. The secret objective stays hidden from the
   other players for the whole game.
7. Choose a first player at random; they take the black token on their starter card.

The **centre display** is the 2 face-up resource cards and the 2 face-up gold cards. In physical
layout they form two columns: `(resource a, gold a)` and `(resource b, gold b)` — the columns are
the pairs indexed by position (left pair / right pair). The solo variant depends on this layout
(§11).

> Deck exhaustion is **not** reshuffling: once a deck is empty it stays empty, and the face-up slots
> of that type are simply not refilled.

---

## 3. Turn sequence

Turns are taken clockwise. On your turn you **must**, in this order:

**3.1 Play one card from your hand.**
Choose one of the 3 cards in hand, choose the side (front or back), choose a legal position
(§4), and place it. If the card grants immediate points, move your token on the score track
immediately (§7).

**3.2 Draw one card.**
Choose exactly one of:
- one of the 2 face-up resource cards,
- one of the 2 face-up gold cards,
- the top card of the resource deck,
- the top card of the gold deck.

The taken face-up card is immediately replaced by the top card of the matching deck (if that deck
is not empty; if it is empty the slot stays empty). A card drawn from a deck is not revealed to the
other players (in a console implementation, this only matters for log messages).

Hand size returns to 3 after the draw.

> A player always has a legal placement available (see §4.4), so "cannot play" never blocks a turn.

---

## 4. Play area and placement legality

### 4.1 Geometry

Model the play area as an integer lattice of card **centres**. Two distinct cards are
**corner-adjacent** iff their centres differ by exactly `(±1, ±1)`. Cards are never edge-adjacent
and never share a centre.

Each pair of corner-adjacent cards overlaps exactly on one corner of each card:
if `A` is at `(x, y)` and `B` is at `(x+1, y+1)`, then `B` covers `A`'s **bottom-right** corner and
`A` covers `B`'s **top-left** corner.

Corner naming used everywhere:

| Offset of the neighbour | Corner of the neighbour that is covered |
|---|---|
| `(+1, +1)` (down-right) | bottom-right |
| `(+1, −1)` (up-right) | top-right |
| `(−1, +1)` (down-left) | bottom-left |
| `(−1, −1)` (up-left) | top-left |

The **newly placed card always sits on top**: all four of its corners are visible when it is placed,
and no existing card covers it.

### 4.2 Legality

A placement of card `c` at empty cell `p` is legal iff:

1. `p` is not occupied; **and**
2. at least one card already in the play area is corner-adjacent to `p` and has, on its facing
   corner, a **visible and not yet covered** corner; **and**
3. `c` satisfies the gold-card requirement, if `c` is a gold card played front side up (§6).

That is all: no rule forbids covering a hidden corner of a neighbouring card, and a card may
simultaneously cover visible corners of up to 4 different cards (one per neighbour). Because
adjacency is diagonal, a placement can never cover two corners of the same card, so the rule "it
cannot cover more than one corner of the same card" is satisfied by construction.

> **[DECISION] Hidden corners do not block.** A hidden corner cannot be used as an anchor (no
> corner to cover), but it does not make a position illegal if the position is anchored by another
> neighbouring card's visible corner. Rationale: the rule only requires covering "one or several
> visible corners"; the new card is on top and its own hidden corner is irrelevant (the rulebook
> explicitly says only the card already in the play area must show the necessary corners).
> **[VERIFY]** The reference Java project treats a hidden facing corner as *blocking* that cell.
> Both readings are implementable behind one boolean (`hidden_corner_blocks`); pick one, document
> it, and test it. Recommendation: `false`.

### 4.3 Effects of a placement

For each corner-adjacent neighbour whose facing corner is visible and not yet covered:
mark it covered and remove its symbol from the owner's visible inventory.

The placed card's 4 corners are visible; add their symbols to the inventory. If the card is played
**back side up**, add its permanent resource instead (1 symbol of its kingdom). If it is a starter
card played front side up, add its listed permanent resources.

### 4.4 Non-blocking guarantee

A card can be placed at any empty cell adjacent to a visible corner, regardless of the card's own
corners. Hence as long as the play area is non-empty and has at least one visible corner, at least
one position exists. A fresh starter card always has at least one visible corner. The game cannot
deadlock.

### 4.5 Gold-card requirement

A **gold card played front side up** may be placed only if, **before** the placement, the player's
visible inventory contains at least the required count of each kingdom required by the card.
Resources covered **after** the placement do not invalidate the placement. A gold card played
**back side up** has no requirement.

---

## 5. Deck composition (from data, see §12)

For each of the 4 kingdoms, the 10 resource cards are:

| Pattern | Count | Points |
|---|---|---|
| 2 own-kingdom corners | 4 | 0 |
| 1 own-kingdom corner + 2 foreign symbols (other kingdoms and/or objects) | 3 | 0 |
| 1 own-kingdom corner + 2 empty/hidden corners | 3 | **1** |

For each kingdom, the 10 gold cards are:

| Type | Count | Points on placement | Requirement |
|---|---|---|---|
| "1 point per visible object of type T" (T = feather / potion / scroll, one card each) | 3 | computed | 2 own + 1 foreign |
| "2 points per corner covered **by this card**" | 3 | computed | 3 own + 1 foreign |
| fixed 3 points | 3 | 3 | 3 own |
| fixed 5 points | 1 | 5 | 5 own |

Resource cards score the number printed in their banner: twelve of the forty print 1,
the rest print nothing and score 0. A card played face down always scores 0.

---

## 6. Immediate scoring (gold cards)

Only gold cards score on placement, and only when played front side up.

| Condition code | Rule | Points |
|---|---|---|
| `fixed` | printed value | 3 or 5 |
| `forEachCorner` | 2 points **per corner this card covers when it is placed** | `2 × covered_corners` |
| `forEachObject` | 1 point **per object symbol of the given type currently visible in the player's play area, this card included** | `count(T)` |

Important details:

- `forEachCorner` is evaluated **once, at placement**: only the corners covered by this very card
  (0–4) count. Later placements that cover more corners give nothing.
- `forEachObject` includes the card itself (its own corner objects count) and is **not** retroactive:
  objects added later do not add points to an already-placed card. It is a one-shot evaluation at
  placement time.
- Covered corners do not count for `forEachObject` (they are no longer visible), but the card's own
  newly placed corners are all visible, so they do count.
- Back-side-up gold cards never score on placement.

---

## 7. End of game

**Trigger.** The end of the game is triggered as soon as either:
- a player reaches **20 points or more**, or
- **both** the resource deck **and** the gold deck are empty.

The trigger does not stop the turn in progress.

**Final phase.** The round in progress is completed, then **every player plays one extra turn**.
Concretely, if player `p` (0-based, `N` players) triggers during their turn in round `r`, the game
ends after the remaining players of round `r` have played and one whole extra round has been played:
`(N − 1 − p) + N` further turns.

**Final scoring.** Each player adds, to their score-track points:
- the 2 common objectives (if satisfied), and
- their secret objective (if satisfied).

Objectives are evaluated **independently**: the same card may be counted for several objectives,
but **each card may be counted only once per objective** (no double counting inside one objective).

**Winner.** Most total points. Tie-break 1: most points from objective cards. Tie-break 2: shared
victory.

---

## 8. Objective cards

16 cards, four families. Each family's scoring is described below in implementation terms.
All counts are over the player's **visible inventory** unless stated otherwise.

### 8.1 Diagonal pattern — 4 cards, 2 points each

*"Get 2 points for each identical pattern in your play area"*, direction and colour matter.

- 3 cards of the **same kingdom** on **three consecutive cells of one diagonal line**, and only
  along the direction printed on the objective card:
  - `bottomLeftToTopRight`: each next card is one step `(+1, -1)`;
  - `topLeftToBottomRight`: each next card is one step `(+1, +1)`.

  The opposite diagonal does **not** score for this card. Three cards of the right kingdom on the
  wrong diagonal are worth nothing.
- A card belongs to at most one pattern of this objective.

**Algorithm.** Walk only the objective's own direction. For every card of the kingdom that has no
predecessor one step back, measure the run forward; a run of length `n` contributes `n div 3`
patterns, because that is the largest number of disjoint triples on the line. Diagonal direction is
therefore part of the card, not a free choice: cards 87 and 89 count `/`, cards 88 and 90 count `\`.

### 8.2 L-shaped pattern — 4 cards, 3 points each

*"Get 3 points for each identical pattern in your play area"*.

- Three cards: **2 of the primary kingdom** and **1 of the secondary kingdom**.
- The two primary cards sit one above the other in the same column, two rows apart
  (`(x, y)` and `(x, y + 2)`, so they are not neighbours and cannot anchor each other).
- The single secondary card is the elbow: it touches both primary cards diagonally, at
  `(x, y + 1)`, and it sits on the side named by `Direction`:

  | `Direction`          | single card at            | picture (P = primary, S = single) |
  |----------------------|---------------------------|-----------------------------------|
  | `bottomRightCorner`  | `(+1, +1)` of the pair    | `P` above `P`, `S` to their right |
  | `bottomLeftCorner`   | `(-1, +1)` of the pair    | `P` above `P`, `S` to their left  |
  | `topRightCorner`     | `(+1, -1)` of the pair    | `P` above `P`, `S` to their right |
  | `topLeftCorner`      | `(-1, -1)` of the pair    | `P` above `P`, `S` to their left  |

  The two `bottom*` names put the single card at the lower corner of the pair, the two `top*` names
  at the upper corner; `*Right` puts it to the right of the pair, `*Left` to the left. A mirrored
  elbow therefore does **not** score for the card, which is why four L-shaped objectives exist.
- The column is `2` apart, not `1`: cards one row apart cannot exist, because `x + y` stays even.
- A card belongs to at most one pattern of this objective.

**Algorithm.** For every card of the secondary kingdom, look at `(-1, ±1)` or `(+1, ±1)` according to
`Direction`; if both cells hold primary cards, the triple is a pattern. Then take the largest set of
pairwise disjoint triples, because a card belongs to at most one pattern.



### 8.3 Kingdom collector — 4 cards, 2 points each

For one given kingdom `K`: `2 × ⌊visible_count(K) / 3⌋`.

`visible_count(K)` counts every visible corner symbol of kingdom `K` plus every permanent resource
of kingdom `K` (starter fronts, card backs).

### 8.4 Object objectives — 4 cards

- **Set of 3 different objects**, 3 points: `3 × min(count(Feather), count(Potion), count(Scroll))`.
- **Pair of identical objects** (one card per object type), 2 points:
  `2 × ⌊count(T) / 2⌋`.

Objects only ever appear on card corners (never as permanent resources).

### 8.5 Summary table

| Id range (data) | Family | Points per pattern | Pattern size |
|---|---|---|---|
| 87–90 | diagonal | 2 | 3 cards |
| 91–94 | L-shape | 3 | 3 cards |
| 95–98 | kingdom collector | 2 | 3 symbols |
| 99 | 3 different objects | 3 | 3 symbols |
| 100–102 | paired objects | 2 | 2 symbols |

---

## 9. Solo mode — against Tybor Kwelein

Source S3. This mode is fully deterministic and needs no search algorithm; it is an *automa*, not a
playing opponent.

### 9.1 Setup

1. Build the decks and reveal 2 resource + 2 gold face-up cards as usual.
2. Take **one resource card of each of the 4 kingdoms** from the resource deck, and lay them out
   **back side up** in a line in front of Tybor. These are **Tybor's resources**: one column per
   kingdom, each column holding a stack of face-down cards. His inventory is
   `count[kingdom] = size of that column`.
3. Tybor gets **no starter card** and **no secret objective**.
4. The human player sets up normally (starter card, 2 resource + 1 gold in hand, 2 common
   objectives revealed, 2 objective cards of which 1 is kept as secret).
5. Place Tybor's token and the player's token both on **0**. The player takes the black first-player
   token and plays first.

### 9.2 Turn

The player plays a normal turn. **Then** Tybor plays, evaluating **each of the two centre-display
columns independently** (column `a` = left pair, column `b` = right pair; each column contains one
face-up resource card and one face-up gold card).

For each column, apply the first matching step:

1. **Can Tybor pay for this column's gold card?**
   If `TyborInventory[K] ≥ cost[K]` for all four kingdoms, then Tybor **discards** that gold card
   and **scores its printed point value only** — the special condition is ignored: a
   "1 point per feather" card scores exactly 1, a "2 points per covered corner" card scores
   exactly 2. Reveal a new gold card to refill the slot.
2. **Is that gold card worth 5 points, or does it match one of the two common objectives?**
   If yes, Tybor **takes** the gold card, turns it **back side up**, and adds it to his kingdom
   column (so he gains 1 resource of the card's kingdom). Reveal a new gold card to refill.
3. **Otherwise**, Tybor **takes the resource card of that column**, turns it back side up, and adds
   it to his kingdom column (gaining 1 resource of its kingdom). Reveal a new resource card.

Exactly one card is taken or discarded per column, hence exactly two per Tybor turn.

A gold card **matches a common objective** iff either:
- the objective is object-based (`3 different objects` or `pair of objects`) and the gold card shows
  one of the indicated object symbols on a **front** corner, or
- the objective is kingdom/pattern-based (diagonal, L-shape, kingdom collector) and the gold card's
  **kingdom equals the objective's primary kingdom**.

> **[DECISION]** The rulebook says "the dominant colour of the objective (green and blue in this
> example)". The objectives with two colours (L-shapes) have a primary and a secondary kingdom; the
> dominant one is taken to be `PrimaryKingdom`. The solo rules' object-matching wording ("one of the
> indicated objects") is implemented as "at least one front corner of the gold card carries one of
> the object symbols named by the objective"; for the "3 different objects" objective any object
> symbol matches.

### 9.3 End of game and scoring

Same trigger as the base game (20 points, or both decks empty). The player keeps playing solo turns
honouring the final phase. At the end:
- the **player** scores the 2 common objectives and their secret objective;
- **Tybor scores no objective points at all**;
- the player **wins iff `player_total > tybor_total`**. Otherwise Tybor wins (a draw is a loss for
  the player).

### 9.4 Difficulty

| Level | Adjustment |
|---|---|
| Easy | Setup: give Tybor only **2** resource cards, of two different kingdoms (instead of 4). |
| Normal | As described above. |
| Hard | Start Tybor's token on cell **4** of the score track. |

### 9.5 Notes for the implementation

- Tybor's decisions depend only on his inventory and the two visible pairs → a pure function
  `TyborDecision decide(column)`, trivially testable.
- Tybor never has a play area, never covers corners and never loses resources: his inventory is
  monotonically non-decreasing. This makes the automa easy to test but also means the difficulty
  scales only through the starting resources/points.
- Refills after Tybor's action follow the same rule as the player's draw: take from the deck of the
  same type, or leave the slot empty if that deck is empty.

---

## 10. Data model implied by the rules

```
Kingdom      : Fungi | Plant | Animal | Insect
Object       : Feather | Potion | Scroll
Symbol       : Kingdom | Object | Empty | Hidden
Corner       : { symbol, covered: bool }
CardSide     : { ul, ur, bl, br : Corner, permanent : Symbol[] }
Card         : { id, kind, kingdom, front : CardSide, back : CardSide, name }
CardKind     : Resource | Gold | Starter | Objective
GoldFront    : Card + { points_rule, cost[4] }
Objective    : { id, family, points, kingdom_primary?, kingdom_secondary?, object?, direction? }
PlayArea     : { cells: (x,y) -> Card, inventory: multiset<Symbol> }
Player       : { name, colour, play_area, hand[3], secret_objective, score }
Game         : { players, decks, centre_display, common_objectives, turn_index, phase }
```

Reusable design notes for the report:

- `Objective` as a **polymorphic evaluation strategy** (`fetchPoints(play_area)`) is the cleanest
  extension point: adding an expansion objective is one new subclass plus one JSON entry.
- The placement rule is a pure predicate `bool canPlace(play_area, card, side, x, y)` — it belongs to
  the model/controller, never to the view.
- `CardSide` should be immutable; only `Corner::covered` is mutable state, and it can be derived
  instead of stored if the play area is kept small (simpler, less error-prone).

---

## 11. Official wording, for reference

> **Placement rule.** The card must cover one or several visible corners of cards already present in
> their play area. It cannot cover more than one corner of the same card. Only the card already
> present in the play area must show the necessary visible corners, not the card you're placing down.
>
> **Gold cards rule.** To place the Gold cards, the player must possess the indicated resources
> visible in their play area. The resources must be visible before they place the card, but they may
> be covered afterwards.
>
> **End of game.** The end of the game is triggered when a player reaches 20 points (or more) or if
> the two decks are empty. Players finish the round and then each have a last turn before the game
> ends.

---

## 12. Card data (`data.json`) — schema, validation, known issues

### 12.1 Structure

```
{
  "Game":           { counts, kingdoms, resources },
  "ResourceCards":  { "list": [ 40 objects ] },
  "GoldCards":      { "list": [ 40 objects ] },
  "StarterCards":   { "list": [ 6 objects ] },
  "ObjectiveCards": { "list": [ 16 objects ] }
}
```

**Common card fields**: `Id`, `FrontImage`, `BackImage`, `FrontSide`, `BackSide`.
A side has `UpperLeftCorner`, `UpperRightCorner`, `BottomLeftCorner`, `BottomRightCorner`.
A corner value is one of `Animal | Plant | Fungi | Insect | Feather | Potion | Scroll |
EmptyCorner | "null"` (the *string* `"null"`, not JSON `null` — a serialization smell worth fixing).

**Resource card**: `Kingdom`, `Points` (0 or 1), `PermanentResources` (count, on the back).

**Gold card**: `Kingdom`, `Points`, `Condition` (`"null" | forEachFeather | forEachPotion |
 forEachScroll | forEachCorner`), `FungiCost`, `PlantCost`, `AnimalCost`, `InsectCost`,
`PermanentResources`.

**Starter card**: `FrontSide.PermanentResourceNumber`, `FrontSide.PermanentResource` (array of
kingdom names), same for `BackSide`. Back permanent resource is always absent (0/"null").

**Objective card**: `Points`, `Condition`, `Direction`, `PrimaryKingdom`, `SecondaryKingdom`,
`Resource`, `Name`, `Description`. `Condition` values: `diagonalPlacingRed|Green|Blue|Purple`,
`LShapedPlacingRed|Green|Blue|Purple`, `forEach3KingdomResourcesFungi|Plant|Animal|Insect`,
`forEach3DifferentItems`, `forEach2Scrolls|Potions|Feathers`.

Colour ↔ kingdom mapping used by the condition names (data convention, confirm on the real cards):
`Red = Fungi`, `Green = Plant`, `Blue = Animal`, `Purple = Insect`.

### 12.2 Counts — verified consistent

- 40 resource (10 per kingdom), 40 gold (10 per kingdom), 6 starter, 16 objective.
- Resource cards: 28 worth 0, 12 worth 1 (3 per kingdom).
- Gold cards: 12 × 1 point, 12 × 2 points, 12 × 3 points, 4 × 5 points.
- Gold requirements: 24 cards total cost 3, 12 cards total cost 4, 4 cards total cost 5.
- Backs of resource and gold cards: 4 × `EmptyCorner`, plus 1 permanent resource.
- No `null` corner on any back side.

### 12.3 Schema gaps to fix before use

1. **`Condition` on objective cards duplicates `PrimaryKingdom`** — keep one source of truth.
2. **`"null"` as a string** should be a real JSON `null` (or better, an explicit `"Hidden"` token).
3. **No stable id for "permanent resource on a back"** — it is implied by `Kingdom` +
   `PermanentResources`, which works but should be explicit in our own schema.
4. **`Resource` on objective cards** is `"null"` for every non-objective family; fine, but our
   schema should use a proper optional field.
5. **No card name for resource/gold cards** — not needed for the game, but the console view wants
   short labels.

### 12.4 Data defects and unverified values

| Id | Issue | Impact |
|---|---|---|
| 70 (Animal gold, 5 points) | `Condition = "forEachPotion"` while every other 5-point card has `Condition = "null"` and costs 5 of its kingdom | **Provable error**: a 5-point card cannot also be a "1 point per potion" card. Should be `Condition = "null"`. |
| 85 (starter) | `PermanentResourceNumber = 5` but `PermanentResource` lists only 3 kingdoms | **Provable inconsistency**; either the count or the list is wrong. |
| 47–50, 57–60, 67–70, 77–80 | all fixed-point cards cost **N of their own kingdom only** | Plausible but suspicious: real cards vary the requirement mix. Verify card by card against the physical cards. |
| 41–80 gold cost matrix | costs look regularised (2 own + 1 foreign, 3 own + 1 foreign, 3 own, 5 own) | Same remark: this is a *pattern*, not necessarily the printed values. |
| starter 81–86 | corner/permanent distribution looks plausible | Verify. |

**Recommendation.** Before writing the C++ card factory, produce our own `cards.json` from the
physical cards (or from the official card list) and keep the third-party file only as a
cross-check. A 102-card table is quick to check by hand and is worth it: a wrong cost on one gold
card is an invisible rules bug that costs points in the report.

### 12.5 Validation rules for our own loader

The loader must reject a data file unless:
- every card id is unique across all four lists;
- every side has exactly 4 corners, each with a valid symbol token;
- resource cards have `Points ∈ {0,1}` and exactly one `Kingdom`;
- gold cards have integer costs ≥ 0, at least one non-zero, and a `Condition` consistent with
  `Points` (1 for object-conditions, 2 for corner-condition, 3/5 for fixed);
- objective cards of family `diagonal`/`L` have a `Direction` and a `PrimaryKingdom`;
- objective ids referenced by the game exist in the deck.

---

## 13. Open points to settle with the teaching staff

1. **"Cartes esprits"** (assignment §1: "en utilisant éventuellement les cartes esprits").
   The expression does not appear in the official rulebook (EN or FR), nor in the official solo
   variant, and the base game has exactly four kingdoms. It is almost certainly the *example
   extension* the assignment wants us to design for (the assignment itself points at a Ludikbazar
   article about a hypothetical future extension). **It is marked "éventuellement" = optional.**
   Recommended position: do **not** implement it, but make it the worked example of §"how our
   architecture absorbs a new card type" in the report, with the exact list of classes to add.
   Worth a one-line written question to the teacher/TA to be safe.
2. **Hidden corners** — blocking or not (§4.2). Pick, document, test.
3. **Report language** — the course note says video and report may be in Chinese, but the user's
   instruction is **English**; report and source comments in English, keep the French rules
   vocabulary in a glossary.
4. **Console-only** is enough for the interface criterion (the assignment's sentence is truncated
   but §"Conseils" says appearance is not graded). A rich TUI is the right target.

---

## 14. Acceptance scenarios (to turn into tests)

| # | Scenario | Expected |
|---|---|---|
| T1 | Place the 2nd card of a game | Only the 4 diagonal neighbours of the starter are candidates; a cell whose only facing corners are hidden/absent is rejected |
| T2 | Cover a corner holding a symbol | The symbol disappears from the inventory; the covering card's own corners appear |
| T3 | Cover two visible corners of two different cards with one placement | Legal; both are covered |
| T4 | Place a gold card without the required visible resources | Rejected, no state change |
| T5 | Place a gold card, then cover one of the resources it required | Still legal, placement stays valid |
| T6 | `forEachObject` gold card placed with 3 potions visible | Scores 3, not 4 later when a 4th potion appears |
| T7 | `forEachCorner` gold card covering 2 corners | Scores 4 |
| T8 | Reach 20 points | Game does not end immediately; remaining round + 1 turn each |
| T9 | Both decks empty at the same time as a face-up card being taken | Trigger fires; display slot is not refilled |
| T10 | Tie on total points | Tie-break on objective points, then shared victory |
| T11 | Diagonal objective with 6 aligned cards | 2 patterns = 4 points |
| T12 | L objective with two overlapping candidate patterns | Only disjoint patterns count |
| T13 | Solo: Tybor can afford the left gold card | Discards it, scores its printed value only, refills, no resource gained |
| T14 | Solo: Tybor cannot afford but the gold card is 5 points | Takes it, gains its kingdom resource |
| T15 | Solo: Tybor cannot afford and the card matches a common objective | Takes the gold card, not the resource card |
| T16 | Solo end of game | Tybor scores no objective points; the player wins only with a strictly higher total |

---

*End of specification.*

## 15. Spirit cards (project variant)

The brief allows playing "eventuellement les cartes esprits"; the deck contains none,
so this is a house rule with one card per player.

- **Setup.** Each player is dealt one spirit card, drawn from the seven symbol classes
  (four kingdoms, three objects) without replacement.
- **Use.** Once per game, on your own turn, before placing your card: choose one card in
  your hand and the spirit strengthens it. That card keeps one extra symbol on both
  faces for the rest of the game.
- **Effect.** Only the permanent symbols change: the extra symbol counts for costs,
  for objectives and for the opponent's view of your board. Points, corners and
  placement legality are untouched.
- **Representation.** The strengthened card is a decorator over the original, created
  once per (card, spirit) pair and shared, so a card keeps its identity and the game
  stays copyable.
