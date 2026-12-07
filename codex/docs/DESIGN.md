# Codex Naturalis —— 设计说明

每节一段陈述，后附一小段代码；补充说明写在代码注释里。

## 第 1 章 卡牌族

### 1.1 一个基类与四个子类

五种牌共用正反两面、四个角、一个编号与一个点数，区别在界、成本与计分方式。抽象基类 `Card` 持有共有的三样，四个子类各自补上差异：`ResourceCard`、`StarterCard`、`GoldCard`、`SpiritCard`。

```cpp
class Card {                                    // 抽象基类
public:
    virtual CardKind getKind() const = 0;
    virtual std::optional<Kingdom> getKingdom() const = 0;     // 起始卡没有界
    virtual std::vector<Symbol> getPermanent(Side s) const = 0;
private:
    int id;
    std::array<std::array<Symbol, 4>, 2> corners;   // [面][角]
    int points;
};
```

### 1.2 属性放在哪一层

一条属性放在基类还是子类的判据是：**是否每张牌都有，且取值互不相同**。编号、四角、点数是所有牌共有的结构，留在基类；界只有资源卡与金卡有，成本与计分方式只有金卡有，各归其类。

```cpp
class ResourceCard : public Card { private: Kingdom kingdom; };
class StarterCard  : public Card { private: std::vector<Symbol> frontPermanent; };
class GoldCard     : public Card {
private:
    Kingdom kingdom;
    SymbolCounts cost;      // 正面朝上时必须先付
    GoldScoring scoring;
};
```

### 1.3 操作分四类

接口按调用方需要分成四类：查询（`getId`、`getCorner`）、算法钩子（`canPay`、`placeScore`）、输出（`print`）、构造。项目里没有修改器——牌一旦造出来就是只读的，理由见 1.5。

```cpp
// 查询：const，无副作用
Symbol getCorner(Side s, CornerPosition p) const;

// 算法钩子：由子类决定行为，基类给默认实现
virtual bool canPay(const SymbolCounts& visibleBefore) const;               // 默认 true
virtual int placeScore(int coveredCorners, const SymbolCounts& visibleAfter) const;   // 默认牌面点数
```

### 1.4 三个纯虚与两个默认实现

界、种类、永久符号对每个子类都不同，做成纯虚；支付与计分对大多数子类相同，做成带默认实现的虚函数。资源卡与起始卡不覆盖任何一个，金卡覆盖两个，精灵卡全部转发。

```cpp
// 纯虚：四个子类都必须回答，答案各不相同
virtual CardKind getKind() const = 0;
virtual std::optional<Kingdom> getKingdom() const = 0;
virtual std::vector<Symbol> getPermanent(Side s) const = 0;

// 带默认实现：金卡改写计分
bool Card::canPay(const SymbolCounts&) const { return true; }
int Card::placeScore(int, const SymbolCounts&) const { return points; }
```

### 1.5 牌不可拷贝

整份牌表在进程内只有一份，棋盘、手牌、明置区都存 `const Card*`。禁止拷贝从类型上杜绝了"同一张牌出现两个实例、编号重复"。

```cpp
Card(const Card&) = delete;
Card& operator=(const Card&) = delete;
```

### 1.6 装饰器：精灵卡

精灵卡给一张已有的牌永久增加一个符号。为全部组合写子类需要 714 个类；在 `Card` 里加一个字段会让每张牌背一个空位，且牌不再是只读的。`SpiritCard` 持有被装饰的牌的引用，只改写 `getPermanent`。

```cpp
class SpiritCard : public Card {
public:
    SpiritCard(const Card& inner, Symbol spirit);
    std::vector<Symbol> getPermanent(Side s) const override;   // inner 的符号 + spirit
private:
    const Card& inner;
    Symbol spirit;
};
const Card* empower(const Card& card, Symbol spirit);   // 一卡一符一份，全进程共享
```

### 1.7 类图与多重性

```
        Card  ──▷ ResourceCard / StarterCard / GoldCard / SpiritCard
         ▲                              │
         └──────── SpiritCard 装饰 1 个 Card

Board 1 ── *  PlacedCard * ── 1  Card     牌可被多局、多次引用，故为指针
Game  1 ── 1..4 Player ;  Player 1 ── 1 Board
```

### 1.8 新增一张牌

加数据，不改类。牌表由 `tools/gen_data.py` 从 `assets/data.json` 生成，新增一张即多一条记录；只有出现"结构性差异"（新的计分方式、新的牌种）时才回到子类。

```cpp
// data.hpp 里新增一行（生成物，不手改）
GoldCard(41, ..., Kingdom::Fungi, SymbolCounts{...}, GoldScoring::Corners)
```

## 第 2 章 棋盘与落子

### 2.1 逻辑格与偏移

棋盘是斜向格阵：可落子的格满足 `x + y` 为偶数，两张牌相邻当且仅当坐标差是四个对角步之一。所有方向关系都从一张偏移表导出，`opposite(p) = 3 - p` 是它唯一的派生式。

```cpp
constexpr Offset offsetOf(CornerPosition position) {
    switch (position) {
        case CornerPosition::TopLeft:     return {-1, -1};
        case CornerPosition::TopRight:    return {1, -1};
        case CornerPosition::BottomLeft:  return {-1, 1};
        case CornerPosition::BottomRight: return {1, 1};
    }
    return {0, 0};
}
constexpr CornerPosition opposite(CornerPosition p);   // = 3 - p
```

### 2.2 相邻两牌共享一个角

一张牌占 3×3 的细格，中心格是牌面、四角是四个符号。两张相邻牌的坐标差是 `(±1, ±1)`，因此在细格模型里它们恰好共享一个角格。棋盘不需要为"牌与牌的接触边"额外建模，覆盖关系就是"我的角格上有邻牌的角格"。

```
       T L       一张牌的细格（3×3）：
   ┌────┬────┬────┐    四角 = 符号位
   │ TL │    │ TR │    中心 = 牌面（点数）
   ├────┼────┼────┤
   │    │ 面 │    │    相邻牌沿对角插入 1 格
   ├────┼────┼────┤
   │ BL │    │ BR │
   └────┴────┴────┘
```

### 2.3 覆盖位属于落点，不属于牌

"这张牌的四个角是否被压住"描述的是它在棋盘上的处境，不是牌自身的属性。同一张牌换一局就换一套覆盖状态，所以覆盖位存放在 `PlacedCard` 上，`Card` 保持只读。

```cpp
class PlacedCard {
public:
    bool isCovered(CornerPosition p) const;
    void markCovered(CornerPosition p);      // 单调：只置位，从不撤销
private:
    Coordinate position;
    const Card* card;
    Side side;
    std::array<bool, 4> covered;
};
```

### 2.4 Board 的三个字段

`Board` 只存三样：已落的牌、当前可见的符号计数、有锚点的空格集合。前两个是真状态，第三个是唯一缓存。

```cpp
class Board {
private:
    std::vector<PlacedCard> cards;                        // 已落的牌
    SymbolCounts visible;                                // 未被压住的符号
    std::set<Coordinate, CoordinateLess> frontier;       // 有锚点的空格
};
```

### 2.5 锚点判定

一个空格可以落子，当且仅当它至少有一个邻居、且该邻居朝向它的角不是隐藏角。空角可以当锚点，隐藏角不行。判据写成一次邻域扫描，`canPlace` 在它之上再加两条：格子未被占、正面朝上时付得起。

```cpp
bool Board::canPlace(const Card& card, Side side, Coordinate c) const {
    if (getCoveredCount(c) == 0) return false;      // 没有锚点
    if (isOccupied(c)) return false;
    if (side == Side::Front && !card.canPay(visible)) return false;
    return true;
}
// getCoveredCount 数的是"面朝本格且不是隐藏角的邻居"，是锚点而不是覆盖
```

### 2.6 落子做三件事

落一张牌要同时维护三样：记下新牌、把四个邻居朝向本格的角标为已覆盖并从可见符号里扣除、更新候选格集合。三件事在同一个函数里完成，外界拿不到中间状态。

```cpp
int Board::place(const Card& card, Side side, Coordinate c);
// 1. 四个邻居朝向本格的角标为已覆盖，并从 visible 里扣掉它的符号
// 2. frontier.erase(c)    3. 加入新牌、补上它的锚点     返回压住了几个角
```

### 2.7 缓存只有一个

`frontier` 是整份代码里唯一的缓存。它值得缓存，因为每回合要为三张手牌各问一次"能落在哪"，而候选格只增不减；它也只缓存"空且有锚点"这一件事，符号计数与覆盖状态都在落子时增量维护，不重复。

```
每次落子：frontier 减 1，最多加 4 —— 增量维护，从不重算全盘
读取路径：getLegalPlacements = frontier（外加一次支付检查）
```

### 2.8 类图与多重性

```
Board 1 ── * PlacedCard        牌一旦落下就不再移动
PlacedCard * ── 1 Card         多局共享同一份牌表
PlacedCard 1 ── 1 Coordinate   位置由落点决定，落子后不变
Board 1 ── 1 SymbolCounts      可见符号是棋盘的派生视图
```

## 第 3 章 目标与计分

### 3.1 设计思路：目标是棋盘上的形状

整个游戏可以读成一句话：玩家把牌摆在斜向格阵上，目标卡要求他们在格阵上凑出某种形状。因此目标不是数据，而是**关于偏移的形状描述**——斜线是"沿某个偏移连续三张"，L 形是"单张 + 沿某偏移的两张"，计数族则完全不涉及偏移。计分就是数这些形状在棋盘上有几个互不相交的见证。

```
目标 = 形状（偏移的组合）
计分 = 在 Board 上找见证，按点数折算
形状的参数 = {族, 主色, 次色, 方向}   →  ObjectiveShape
```

### 3.2 数据与规则分离

目标卡只存编号、名字与点数；形状是规则，不进数据。十六张卡按编号绑到形状表上，未知编号属于数据错误。

```cpp
struct ObjectiveShape { ObjectiveKind kind; Symbol first; Symbol second; Direction direction; };
ObjectiveShape shapeOf(const Objective& objective) {
    switch (objective.getId()) {
        case 87: return {ObjectiveKind::Diagonal, Symbol::Fungi, Symbol::None, Direction::BottomLeftToTopRight};
        case 91: return {ObjectiveKind::Elbow, Symbol::Fungi, Symbol::Plant, Direction::BottomRightCorner};
        case 99: return {ObjectiveKind::ObjectSet, Symbol::None, Symbol::None, Direction::None};
        // 其余十三张同构，按编号各占一行
        default: throw Exception("unknown objective id " + std::to_string(objective.getId()));
    }
}
```

### 3.3 方向就是偏移

方向字段有两种含义，都落到 2.1 的偏移上：斜线是"沿哪个步长延伸"，L 形是"主色两张落在单张的哪一侧"。两个函数各返回一个偏移，评分与提示共用它们，不再各写一份。

```cpp
Coordinate lineStep(Direction d) {                  // 斜线的步长
    case Direction::BottomLeftToTopRight: return {1, -1};
    case Direction::TopLeftToBottomRight: return {1, 1};
}
Coordinate elbowArms(Direction d) {                 // L 形两臂相对单张的位置
    case Direction::BottomRightCorner:
    case Direction::TopRightCorner: return {-1, 0};   // 主色在左
    case Direction::BottomLeftCorner:
    case Direction::TopLeftCorner: return {1, 0};     // 主色在右
}
```

### 3.4 斜线：沿偏移取三张

斜线目标只认卡面标注的那个方向，反方向不计。扫描时先跳过"身后还有同界卡"的位置，因此一条长线只从起点被数一次。

```cpp
// diagonalScore：只从"身后没有同界卡"的那张开始
const Coordinate back{-step.getX(), -step.getY()};
if (before 是同界卡) continue;                 // 不是线的起点
triples += (1 + runLength(board, position, step, kingdom)) / 3;
```

### 3.5 L 形：单卡是次色

L 形的三张卡里，单张是次色，上下相邻的两张是主色。方向只决定左右，所以上下两种写法在棋盘上其实是同一个形状——这是 2.1 格阵的必然结果，不是实现的简化。

```cpp
// elbowScore：扫次色卡，查 column ± (0,1) 两格
const Coordinate column{elbowArms(shape.direction).getX(), 0};
const PlacedCard* above = board.getPlacedCard(card.getPosition() + column + Coordinate{0, -1});
const PlacedCard* below = board.getPlacedCard(card.getPosition() + column + Coordinate{0, 1});
// 上下都是主色 → 得到一个三元组；否则跳过
```

### 3.6 一张牌只属于一个 L 形

得分不是"找到几个"，而是"最多能放下几个互不相交的三元组"，因此用分支定界枚举。剩余数量不足以超过当前最优即剪枝，实际规模很小。

```cpp
void packElbows(const std::vector<std::array<Coordinate, 3>>& elbows, std::size_t index,
                const std::vector<Coordinate>& used, int chosen, int& best);
// 选或不选两条分支；chosen + 剩余 <= best 时剪枝
```

### 3.7 计数族不涉及偏移

三个计数族不看形状，只数符号：同界每三个、三种物件各一个、同种物件每两个。它们只读 `Board` 的可见符号计数，因此天然满足 2.3 的覆盖规则——被压住的角不计分。

```cpp
case ObjectiveKind::KingdomTriples:  return visibleCount(board, shape.first) / 3 * points;
case ObjectiveKind::ObjectSet:       return std::min({visibleCount(board, Symbol::Feather),
                                                      visibleCount(board, Symbol::Potion),
                                                      visibleCount(board, Symbol::Scroll)}) * points;
case ObjectiveKind::ObjectPairs:     return visibleCount(board, shape.first) / 2 * points;
// 整除：不成形的余数不得分；三种物件取 min：凑齐一套才算一组
```

### 3.8 一名玩家的三张目标

公共目标两张、秘密目标一张，求和只有一处实现。玩家的落子分与目标分分开存放。

```cpp
int objectiveSum(const Board& board, const std::vector<const Objective*>& objectives);
int playerObjectiveScore(const Game& game, int playerIndex);   // 两张公共 + 一张秘密
```

### 3.9 不给目标卡建子类

牌用子类，因为每张牌的属性不同；目标卡不这么做，因为十六张卡只有五族形状，属性完全相同。族是枚举，形状是表，卡里只留数据。

```cpp
// 判据：属性随实例变化 → 子类（牌的界、成本）
//       形状由编号唯一决定且只有十六种 → 编号即键，不建类
```

### 3.10 类图与扩展

```
Objective ──shapeOf(id)──> ObjectiveShape ──kind──> scoreObjective
Objective ──X── Board          无关联：计分是自由函数，两边都不认识对方
Player ──> Objective 0..1 秘密目标；Game ──> 2 公共目标
```

新增一张目标卡：数据表加一行，`shapeOf` 加一个 case。新增一**族**形状（例如"十字形"）才需要动分派，并同时在 3.3 加对应的偏移函数。

```cpp
// assets/data.json 加一条 → tools/gen_data.py 重新生成
Objective(103, "Diagonal Purple!", 2)
// shapeOf 加一个 case
case 103: return {ObjectiveKind::Diagonal, Symbol::Insect, Symbol::None, Direction::TopLeftToBottomRight};
```

## 第 4 章 牌堆、玩家与单人对手

### 4.1 三个持有者

`model` 里三个持有者，各管一件事：`Deck` 管牌的顺序，`Player` 管一个人的私有状态，`SoloOpponent` 管自动机的资源与分数。三者都不判断规则：能不能放、放下去得几分，由 `Board` 与 `Game` 决定。

```cpp
GameBuilder builder(cards, objectives, seed);
builder.withPlayers({"A", "B"});   // Game 1 -- 2..4 Player
builder.withSolo("A");             // Game 0..1 SoloOpponent
```

### 4.2 `Deck` 只有一个字段

`Deck` 的接口是 pile：从一端取、问大小、问空。内部虽然用 `std::vector` 存，但没有任何按下标访问的操作，所以“从牌堆中间抽一张”在类型层面做不到。

```cpp
class Deck {
public:
    std::optional<const Card*> draw();   // 从一端取，空了返回空
    bool isEmpty() const;
    int getSize() const;
private:
    std::vector<const Card*> cards;      // 唯一字段
};
```

### 4.3 洗牌与中间取牌

洗牌只在构造时发生一次，用 `std::mt19937` 加手写的 Fisher–Yates：`mt19937` 的输出由标准规定，任何编译器都一致，`std::shuffle` 不保证。洗完之后牌堆只剩一个 vector，随机源不再存在。中间取牌只有 `takeKingdom` 一处，只服务单人开局的四张起手。

```cpp
Deck::Deck(std::vector<const Card*> cards, std::uint32_t seed) : cards(std::move(cards)) {
    std::mt19937 rng(seed);
    for (std::size_t i = cards.size(); i > 1; --i) std::swap(cards[i - 1], cards[rng() % i]);
}

const Card* takeKingdom(Kingdom kingdom);   // 唯一的中间取牌，单人开局用
```

### 4.4 `Player` 的八个字段

`Player` 是一个状态容器：名字、棋盘、手牌、秘密目标的两个候选与选定的一张、分数、精灵符号与是否已用。它没有一条规则判断，所有判断都在 `Game`。

```cpp
std::string name;
Board board;
std::vector<const Card*> hand;
std::vector<const Objective*> secretOptions;   // 两张候选
const Objective* secretObjective;              // 选定的那张
int score;
Symbol spirit;      // 开局发的那个符号
bool spiritUsed;    // 一局一次
```

### 4.5 手牌按序号取

手牌是 list：按序号读、按序号拿，可以取中间一张。牌堆是 pile，手牌是 list，两种结构在同一个项目里对照出现——规则决定用哪种，不是习惯。

```cpp
const Card* getHandCard(int index) const;
const Card* takeFromHand(int index);
void addToHand(const Card* card);
```

### 4.6 秘密目标二选一

开局每人发两张秘密目标候选，玩家选一张，另一张作废。选之前游戏不能开始：`Game::getSecretChooser()` 返回等待中的人，输入层据此只接受 `1` 与 `2`。

```cpp
void setSecretOptions(std::vector<const Objective*> options);
void chooseSecretObjective(int index);
int Game::getSecretChooser() const;   // -1 表示都选完了
```

### 4.7 `SoloOpponent` 没有棋盘

自动机没有棋盘、没有手牌，只有四堆资源和一个分数：他的行动在玩家抽牌之后由 `Game::tyborTurn()` 一次跑完，因此不需要回合界面。

```cpp
class SoloOpponent {
public:
    int getScore() const;
    bool canPay(const Card& card) const;   // 资源够不够付成本
private:
    SymbolCounts resources;   // 四界各一堆
    int score;
};
```

### 4.8 精灵挂在玩家上

精灵是玩家的资源，不是牌的属性：`Player` 记一个符号与一个已用标记，`empowerInHand` 把某张手牌换成它的装饰版本。这样精灵不会跟着牌流进牌堆或对手手里。

```cpp
Symbol getSpirit() const;
bool hasSpirit() const;                         // 一局一次
void spendSpirit();
void empowerInHand(int index, Symbol symbol);   // 换牌，不消耗精灵
```

### 4.9 类图与多重性

实心菱形是组合，持有者销毁时被持有者一起销毁；空心菱形是聚合，`Card` 与 `Objective` 由 `CardLibrary` 持有，生命周期比 `Game` 长。

```text
Game 1 ◆-- 2 Deck                资源堆、金卡堆
Game 1 ◆-- 2..4 Player          单人时 1
Game 1 ◆-- 0..1 SoloOpponent
Player 1 ◆-- 1 Board
Player 1 ◆-- 0..3 const Card*    手牌
Player 1 ◆-- 2 const Objective*  候选，选定后其中一张作废
Deck 1 ◆-- * const Card*         聚合
```

### 4.10 扩展

新增一种持有物只动两处：`Player` 加字段，`Game` 在相应时机写入。新增一类持牌者不需要改 `Deck`，它只认 `const Card*`。

```cpp
// 加一个弃置区
std::vector<const Card*> discarded;      // Player 的字段
discarded.push_back(player.takeFromHand(index));   // Game::playCard 里
```
## 第 5 章 回合与建局

### 5.1 一回合两步

一次回合由 `TurnState` 描述：`Place` 时放一张牌，`Draw` 时取一张牌。两个状态之间没有第三条路，`playCard` 与 `drawCard` 各自只在自己的状态下被接受，所以"先放后抽"是类型层面的事实，不靠调用者自觉。

```cpp
TurnState getTurnState() const;   // Place 或 Draw
void playCard(int player, int hand, Side side, Coordinate position);
void drawCard(int player, DrawSource source);
```

### 5.2 谁该行动由索引决定

`turnIndex` 是全局步数，当前玩家是 `turnIndex % players.size()`。没有单独的"当前玩家"字段，因此不存在两个字段互相矛盾的时刻；换人只是 `turnIndex` 加一。

```cpp
int getTurnIndex() const;
int getCurrentPlayerIndex() const;   // turnIndex % players.size()
```

### 5.3 终局有两条路

终局条件只有两个：有人到 20 分，或者牌堆与明置区都没有可抽的牌。触发时不立即结束，而是记下 `lastTurnIndex`，让每个人走完本轮，保证先后手公平。`hasDrawSource()` 把第二条路显式化：抽牌阶段总能取到牌，取不到即判终局。

```cpp
if (!hasDrawSource() || reachedTwenty) {
    lastTurnIndex = (turnIndex / count) * count + 2 * count - 1;
}
bool isFinished() const;   // turnIndex > lastTurnIndex
```

### 5.4 目标只在结束时结算一次

三张目标（两张公共、一张秘密）在 `finish()` 里结算，写进 `score`，之后 `finished` 为真。结算不分散在每次落子时，因为目标之间会互相覆盖——同一张牌可能同时服务两张卡，逐次结算等于重复计分。

```cpp
void Game::finish() {
    for (Player& player : players) player.addScore(playerObjectiveScore(*this, index));
    finished = true;
}
```

### 5.5 自动机的回合接在抽牌之后

单人模式下 `SoloOpponent` 不是玩家，不占 `turnIndex`。玩家抽完牌轮到自动机，`tyborTurn()` 一次跑完他的两列，然后才轮到下一位玩家。这样自动机不需要界面，也不需要回合状态。

```cpp
void Game::advanceTurn() {
    ++turnIndex;
    refillCentre();
    turnState = TurnState::Place;
    if (solo.has_value()) tyborTurn();
}
```

### 5.6 建局只有两种配方

`GameBuilder` 是发牌协议的实现者：多人给一串名字，单人给一个名字并附带自动机。`Game` 的构造函数私有，只有 builder 能建局，发牌顺序不可能被第二处代码写歪。

```cpp
codex::GameBuilder builder(cards, objectives, seed);
builder.withPlayers({"A", "B"});            // 多人
builder.withSolo("A");                      // 单人，多抽四张资源给自动机
codex::Game game = builder.build();
```

### 5.7 发牌顺序是硬约束

`build()` 按固定顺序发牌：洗两副、发起始卡、发手牌、铺明置区、抽公共目标、发秘密目标候选。顺序一换就会重复发牌或漏发，所以它只写一次，且用 `friend` 把构造权限关在 builder 里。

```cpp
// build() 的顺序
Deck(resources, seed); Deck(golds, seed * 2654435761u + 1u);
// 起始卡 → 手牌 2 资源 + 1 金 → refillCentre → 2 公共 → 2 秘密
```

### 5.8 类图与多重性

`Game` 是唯一持有牌堆与中心区的地方；`GameBuilder` 只在建局期间存在，建完即弃，因此它与 `Game` 是依赖关系，不是持有关系。

```text
GameBuilder ..> Game          依赖：建局期间临时对象
Game 1 *--- 2 Deck
Game 1 *--- 2..4 Player
Game 1 *--- 0..1 SoloOpponent
Game 1 *--- 4 const Card*     中心明置区
Game 1 *--- 2 const Objective* 公共目标
```

### 5.9 扩展

新增一种终局条件只改 `checkEndTrigger`；新增一种建局模式（例如固定牌序的调试局）只加一个 `GameBuilder` 方法，`Game` 不动。

```cpp
GameBuilder& withFixedOrder(const std::vector<int>& ids);   // 调试用
```

## 第 6 章 输入、日志与库

### 6.1 输入层只做翻译

`Session` 把一次按键翻译成一次领域调用，自己不判断规则。合法性由 `Game` 抛异常，`Session` 接住并转成状态行文字；界面因此永远不需要知道规则细节。

```cpp
std::string handleKey(char key, Game& game, Recorder& recorder);
// 返回空串表示成功，非空就是要显示在状态行的错误
```

### 6.2 三个阶段三张表

`Phase` 决定按键怎么解释：`Observe` 走焦点、`Place` 走候选格、`Draw` 走六个来源。三张表分开写，读代码时不必同时装下别人的分支。

```cpp
switch (phase) {
    case Phase::Observe: return observeKey(key, game, recorder);
    case Phase::Place:   return placeKey(key, game, recorder);
    case Phase::Draw:    return drawKey(key, game, recorder);
}
```

### 6.3 三条不变量

光标永远在候选格里（移动只在 `getCandidates` 之间跳，翻面后由 `reanchor` 拉回）；阶段永远与画面一致（`render` 只读 `phase`）；无意义的键什么都不做。三条都由结构保证，不靠额外检查。

```cpp
void Session::reanchor(const std::vector<Coordinate>& candidates) {
    if (std::find(candidates.begin(), candidates.end(), cursor) == candidates.end())
        cursor = candidates.front();
}
```

### 6.4 精灵选择是临时状态

按 `s` 进入、`1`-`3` 指定手牌、再按 `s` 取消。这个模式只存在于一次按键序列里，用 `Session` 的一个布尔量表示，不进 `Game`，也不进日志之外的任何地方。

```cpp
bool choosingSpirit;   // 只在 observeKey 里读写
```

### 6.5 日志记录的是命令

`Recorder` 逐条记下玩家做了什么，而不是记结果：`play`、`draw`、`choose`、`spirit`。重放时按同样顺序执行同样的命令，状态自然复现——这是命令模式的最小形态。

```text
seed 12345
choose 0
play 0 1 F 2 4
spirit 0 0
draw 0 5
```

### 6.6 重放靠命令不靠快照

`applyActions` 读日志、逐条调用 `Game` 的公开接口。它不复制任何状态，也不做决策，所以重放既是验证手段（末帧一致即正确），也是联机时可以直接复用的协议。

```cpp
std::string applyActions(Game& game, const std::vector<std::string>& lines);
```

### 6.7 提示用的估值

`recommend.hpp` 用 `Game` 的公开接口给每一个候选落子打分：`recommendAll` 列出所有候选与分数，`recommend` 取最高分，`drawScores` 给六个抽牌来源打分，`threatOf` 看对手拿了什么。权重集中在 `Weights` 三个系数里，改一处即可调整风格。

```cpp
Recommendation recommend(const Game& game, int playerIndex, const Weights& weights = {});
std::vector<ScoredMove> recommendAll(const Game& game, int playerIndex, const Weights& = {});
std::array<double, 6> drawScores(const Game& game, int playerIndex);
```

### 6.8 `CardLibrary` 是唯一的单例

整份牌表与目标表在进程内只构造一次，由 `CardLibrary` 持有并发放。它是装配层的类，`model` 不知道它；`GameBuilder` 收的是牌表引用，所以测试可以塞自己的小牌组。

```cpp
static CardLibrary& getInstance();
const std::vector<std::unique_ptr<Card>>& getCards() const;
```

### 6.9 类图与多重性

`Session` 与 `Recorder` 都依赖 `Game` 而不持有它（引用传参），因此换一局游戏不需要重建界面状态；`CardLibrary` 独立于 `Game`，生命周期最长。

```text
Session ..> Game        依赖：按引用传参
Session *--- 1 Recorder 组合：界面退出时一起销毁
CardLibrary 1 o--- * Card
CardLibrary 1 o--- 16 Objective
```

### 6.10 扩展

新增一个按键只改对应阶段的表；新增一种日志行只改 `Recorder` 的写与 `applyActions` 的读，两处对称；新增一份牌表只改装配层。

```cpp
// 新按键：placeKey 里加一个分支
// 新日志行：Recorder 加一个 recordXxx，applyActions 加一个 kind 分支
```

## 第 7 章 渲染

### 7.1 三段式

渲染分三层：`Canvas` 是字符缓冲，`render` 是自由函数、只往缓冲里写，`Terminal` 负责把缓冲送到终端。模型层不认识这三者，所以换界面（终端、GUI、网页）不需要动规则。

```cpp
void render(const Game& game, const Session& session, Canvas& canvas);
```

### 7.2 尺寸只算一次

`Layout` 按终端列数与行数算出棋盘、面板、明置区、手牌四块矩形与消息行；`Rect` 只存四元组。所有坐标换算都读这两个类，屏幕尺寸变化不会散落到各处。

```cpp
class Layout {
public:
    Layout(int columns, int rows);
    const Rect& getBoard() const;
    const Rect& getPanel() const;
private:
    Rect board, panel, centre, hand;
    int messageRow;
};
```

### 7.3 一个码点一格

`Canvas` 里每个格就是一个 `char32_t` 加一个颜色。终端把每个码点都按一格宽处理，因此框线、方块和符号可以混排而不错位——框线、方块与符号因此可以混排。

```cpp
void put(int column, int row, std::string_view text, Color color = Color::Default);
private:
    std::vector<char32_t> chars;
    std::vector<Color> colors;
```

### 7.4 面板上的目标进度

侧栏里每张目标卡的右侧有一条四格进度条，数值来自 `objectiveProgress`：已经结算的分加上"还差一张"的信用，再除以该卡的点数。四格等于四分之一，足够分辨"还没开始"和"快成了"，又不与卡名争宽度。

```cpp
const double ratio = objectiveProgress(game, index, *objective) / objective->getPoints();
const int filled = static_cast<int>(ratio * 4.0 + 0.5);
std::string bar;
for (int cell = 0; cell < 4; ++cell) bar += cell < filled ? "\u2588" : "\u2591";
canvas.put(column + 21, row, bar, filled == 4 ? Color::Yellow : Color::Gray);
```

### 7.5 只重画变化的格

`toAnsi` 拿上一帧做对比，只对变化的格发一条光标定位加颜色，因此整屏重绘的代价接近局部刷新。光标用绝对定位，避免宽字符或漏发导致的错位累积。

```cpp
std::string toAnsi(const Canvas& previous) const;
```

### 7.6 终端由 `Terminal` 独占

原始按键读取、备用屏、光标隐藏、退出时恢复，全部收在 `Terminal` 的构造与析构里。`main` 拿到 `char`，拿不到任何平台细节。

```cpp
char readKey();            // 方向键已翻译成 'U' 'D' 'L' 'R'
void draw(const Canvas& canvas);
void restore();
```

### 7.7 类图与多重性

`Terminal` 持有上一帧用于差分；`Layout` 由 `render` 每帧构造，不持有；`Canvas` 由 `main` 持有，跨帧复用。

```text
Terminal 1 *--- 1 Canvas   上一帧，差分用
render ..> Layout         每帧构造
render ..> Canvas         写入
main 1 *--- 1 Canvas
main 1 *--- 1 Terminal
```

### 7.8 扩展

新增一块界面区域只改 `Layout` 的构造；换配色只改 `Color` 与 `ansiColor`；换终端库只需重写 `Terminal` 三个方法，`render` 与 `Canvas` 不动。

```cpp
// 新区域：Layout 构造函数里加一个 Rect 与一个 getter
```

## 第 8 章 关系与演化

### 8.1 全项目关系

三类关系各自有归属：组合表示"随主人一起死"（`Game` 的牌堆、玩家、中心区），聚合表示"活得比引用者长"（`Card` 与 `Objective` 由 `CardLibrary` 持有），依赖表示"用完就走"（`Session` 对 `Game`、`GameBuilder` 对 `Game`）。

```text
CardLibrary 1 o--- * Card
CardLibrary 1 o--- 16 Objective
Game 1 *--- 2 Deck
Game 1 *--- 2..4 Player
Game 1 *--- 0..1 SoloOpponent
Player 1 *--- 1 Board
Board 1 *--- * PlacedCard  (按落子顺序)
Session ..> Game
Terminal 1 *--- 1 Canvas
```

### 8.2 模式的取舍

采用九个，放弃四个，理由都写在对应章节里。

```text
工厂方法  GameBuilder 的两种配方
建造者    发牌顺序这一条协议
装饰器    精灵卡：转发一切，只加一个符号
适配器    Session::handleKey 与 Terminal::readKey
命令      Recorder 的行与 applyActions
备忘录    Game 的成员级拷贝
策略      Card::canPay 与 placeScore 的分派
外观      Game 对牌堆、棋盘、玩家的统一入口
单例      CardLibrary
放弃      访问者 迭代器 组合 桥梁
```

### 8.3 加一张目标卡

目标是数据加一条规则：`assets/data.json` 加一条、重跑生成脚本、`shapeOf` 加一个 case。如果它属于已有的五个族之一，计分代码一行不改。

```cpp
case 103: return {ObjectiveKind::Diagonal, Symbol::Fungi, Symbol::None, Direction::BottomLeftToTopRight};
```

### 8.4 加一个符号

`Symbol` 加一个取值，紧跟 `isKingdom`/`isObject` 的判定；`SymbolCounts` 的数组长度随之加一。计数、支付、目标计分都不用改——它们按值遍历，不列举具体符号。

```cpp
enum class Symbol : std::int8_t { Hidden = -1, None = 0, /* ... */ Herb = 8 };
```

### 8.5 加一种牌

`Card` 加一个子类，实现三个纯虚；若要参与支付或计分，再覆盖 `canPay`/`placeScore`。`Board`、`Game`、`Session` 都不需要改，它们只认 `const Card*` 和基类接口。

```cpp
class SpiritCard : public Card {   // 已有的例子：只改 getPermanent
    std::vector<Symbol> getPermanent(Side s) const override;
};
```

### 8.6 分层的铁律

依赖只能从外向内：`view` 依赖 `control` 依赖 `model` 依赖 `types`；`library` 只在装配层出现；`data` 只被生成脚本与装配层读。任何一条反向边都会让"换界面不动规则"这句话失效。

```text
types <- model <- control <- view
           ^
         data           library -> main
```
