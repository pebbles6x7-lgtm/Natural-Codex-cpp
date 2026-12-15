# Codex Naturalis — Rules (implemented)

Concise rules reference for the code in `skeleton/`. The full design rationale is
in the submission report.

## Components

| Component | Count |
|---|---:|
| Resource cards (including 3 spirit cards) | 43 |
| Gold cards | 40 |
| Starter cards | 6 |
| Objective cards | 16 |

Symbols are the four kingdoms (Fungi, Plant, Animal, Insect) and the three objects
(Feather, Potion, Scroll). A card has a front and a back; corners are visible,
hidden, or visible-empty. Backs normally carry one permanent kingdom symbol; starter
backs have none. Gold cards carry a cost and a scoring mode.

The three spirit cards (ids 103–105) are special resource cards: 0 points, no cost,
no permanent symbol, and each face has two hidden corners and two empty corners.
See "Spirit cards" below.

## Setup

1. Shuffle the resource deck (43 cards) and the gold deck (40 cards) separately.
2. Reveal four face-up cards: two resource and two gold. Market columns are
   `(Resource, Gold)` pairs; the state is a four-slot array.
3. Each player takes one random starter card, chooses its side, and starts a board
   from it.
4. Each player draws two resource cards and one gold card.
5. Reveal two common objectives.
6. Deal two objectives to each player; each keeps one secret, the other is set aside.
7. Solo uses the same setup plus the Tybor automaton; the first seat starts.

## A turn

A turn has exactly two parts, in order:

1. **Place** one card from hand, on either side, on a legal position.
2. **Draw** one card from one of the six sources: the four market slots, the
   resource deck, or the gold deck (in that order in the draw state).

An empty source is an error, not a pass. If a deck is empty it stays empty; empty
slots are not refilled from an empty deck.

## Placement

- A new card must touch an existing card diagonally: one of its corners overlaps
  exactly one corner of an existing card. Coordinates use the 3×3 fine-grid model;
  adjacent cards overlap one cell.
- The anchoring corner must be visible and uncovered; a hidden corner cannot anchor.
  An empty visible corner can anchor.
- A card's corners (and permanent symbols) become visible; corners of neighbours
  that are covered stop counting.
- Gold cards additionally require their cost from the player's currently visible
  symbols. Costs are checked before the placement.
- Front-side placement scores the card's immediate points. Gold cards score
  according to their scoring mode (fixed, per covered corner, or per visible
  object); backs score no card points.

## Objectives and final score

Each player scores:

- immediate card points earned during play, plus
- the two common objectives and that player's secret objective.

Objective families: diagonal triple, L-shaped elbow, kingdom triples, one-of-each
object set, and pairs of a named object. A card counts only through visible symbols
or its placed position; covered corners do not score. A single card cannot be used
twice in overlapping L-shapes.

In multiplayer, the highest total wins and ties share the win. In solo, the player
wins only with a strictly higher score than Tybor.

The game ends when a player reaches 20 points or both draw decks are empty. The
current round is completed and every player takes one final turn. If no draw source
remains during a turn, the game ends immediately after that turn.

## Solo (Tybor)

Tybor has resources and a score, no board and no hand. Each column, Tybor:

1. buys the gold card if affordable (scores its points);
2. otherwise takes one resource for a 5-point gold or a gold matching a common
   objective;
3. otherwise takes the column's resource card.

At setup Tybor takes one resource card of each kingdom from the resource deck and
starts with those four resources; spirit cards have no kingdom and are skipped.
During play, if Tybor takes a spirit card from a market column it is removed but
gives no resource. Difficulty changes only Tybor's starting score: easy −3, normal
0, hard +3.

## Spirit cards (project variant)

- The three spirit cards are shuffled into the resource deck and revealed, drawn
  and placed like other resource cards. They can be placed on either face; both
  faces are spirit cards.
- They have no kingdom during play and contribute no visible symbol.
- After the final turn, every player who has at least one placed spirit card must
  choose one kingdom for **all** of that player's placed spirit cards, in seat order.
  There is no skip. Players with no placed spirit card skip this phase.
- The chosen kingdom is used only for objective scoring that names a kingdom
  (diagonal, elbow and kingdom-triples families). It does not change corners,
  permanent symbols, visible-symbol counters, gold costs or gold scoring.
- A spirit card never counts as an object and never adds a symbol by declaration.
