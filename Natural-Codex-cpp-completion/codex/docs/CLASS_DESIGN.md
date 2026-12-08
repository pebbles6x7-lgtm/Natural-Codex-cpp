# Codex Naturalis —— 类设计

本文说明规则模型、输入控制和回放设计。
[当前实现说明书](CODE_DESIGN.md) 和 [UML 类图](CODE_DESIGN_UML.svg) 补充终端界面与联机的类关系。

---

## 0. 一分钟版本

- 四层单向依赖：`types ← model ← control ← view`；`data` 是编译期数据，`library` 是组合根，`record` 提供重放。
- **规则只有一处实现**：`model` 里的 `Board`、`Game` 和几个自由函数；`control` 只做按键翻译，`view` 只画。
- 卡对象全进程唯一，一律用 `const Card*`；覆盖位存在 `PlacedCard` 上，绝不在 `Card` 上。
- 错误分两类：数据错误 `throw Exception`，玩家操作错误返回 `std::string`（空串 = 成功）。
- 随机只有一个来源：`Deck` 构造时的种子，自己实现 Fisher–Yates，跨平台可复现。

---

## 1. 分层与文件

```
                    ┌──────────────┐
                    │   main.cpp   │  模式分派 + 组装
                    └──────┬───────┘
          ┌───────────────┼────────────────┐
          ↓               ↓                ↓
     ┌─────────┐    ┌──────────┐    ┌───────────┐
     │ control │    │  record  │    │  library  │
     │ Session │    │ Recorder │    │ 单例      │
     └────┬────┘    └────┬─────┘    └─────┬─────┘
          └──────────────┼────────────────┘
                         ↓
                    ┌─────────┐
                    │  model  │  规则
                    └────┬────┘
                         ↓
                    ┌─────────┐
                    │  types  │  值类型与枚举
                    └─────────┘
```

| 文件 | 行数 | 职责 |
|---|---|---|
| `skeleton/include/types.hpp` / `src/types.cpp` | 215 / 102 | 值类型与枚举，不 include 项目内任何头 |
| `skeleton/include/model.hpp` / `src/model.cpp` | 371 / 885 | 规则：卡、棋盘、玩家、回合 |
| `skeleton/include/control.hpp` / `src/control.cpp` | 65 / 246 | 按键 → 状态转移 |
| `skeleton/include/record.hpp` / `src/record.cpp` | — | 带座位信息的动作日志与重放 |
| `skeleton/include/library.hpp` / `src/library.cpp` | 27 / 16 | 单例：卡表与目标表 |
| `skeleton/include/data.hpp` | 130 | 由 `tools/gen_data.py` 生成的静态表 |
| `skeleton/include/lan.hpp` / `src/lan.cpp` | — | 房间、座位与 TCP 消息 |
| `skeleton/src/main.cpp` | — | 模式分派、终端菜单和对局循环 |

规则层的依赖方向不可逆：`model` 不认识终端，`types` 不认识任何项目头文件。

---

## 2. types —— 只放值，不放行为

### 2.1 枚举：取值参与计算

| 枚举 | 取值 | 为什么这样编 |
|---|---|---|
| `Symbol` | `Hidden = -1`, `None = 0`, 四界 `1–4`, 三物件 `5–7` | "界"和"物件"共用一套编号，判断只需一次比较 |
| `Kingdom` | `Fungi = 1` … `Insect = 4` | 与 `Symbol` 的前四值对齐 |
| `Object` | `Feather = 5` … `Scroll = 7` | 与 `Symbol` 的后三值对齐 |
| `Side` | `Front = 0`, `Back = 1` | 可当数组下标 |
| `CornerPosition` | `TopLeft, TopRight, BottomLeft, BottomRight`（行优先 0–3） | `opposite(p) = 3 - p`，不额外维护表 |
| `CardKind` | `Resource, Gold, Starter` | |
| `GameMode` | `Multi, Solo` | |
| `ObjectiveKind` | `Diagonal, Elbow, KingdomTriples, ObjectSet, ObjectPairs` | 计分按族分派 |
| `Direction` | 六个 `data.json` 里的方向值 + `None` | 目标卡的方向 |
| `GoldScoring` | 五种金卡计分方式 | |
| `DrawSource` | `LeftResource, LeftGold, RightResource, RightGold, ResourceDeck, GoldDeck` | 前四个是明置槽 |
| `Phase` | `Observe, Place, Draw` | 输入层按它分表 |
| `Color` | 渲染用 | 不在本文范围 |

> 命名规则：`DrawSource` 前四个槽按位置命名（左/右）。`refillSlot` 的布局是偶数槽放资源、奇数槽放金卡，位置稳定而内容随局面变化，所以名字跟随位置。

### 2.2 `Exception`

```cpp
class Exception {
public:
    explicit Exception(std::string info);
    const std::string& getInfo() const;
private:
    std::string info;
};
```

只用于**数据错误**：牌表非法、目标 id 未知、`data.json` 生成物坏掉。
玩家操作错误（付不起成本、格子不合法）不用异常，见 §9。

### 2.3 `Coordinate` 与 `CoordinateLess`

```cpp
class Coordinate {
public:
    constexpr Coordinate(int x, int y);
    constexpr int getX() const;
    constexpr int getY() const;
    constexpr Coordinate operator+(const Coordinate& other) const;
    constexpr bool operator==(const Coordinate& other) const;
    constexpr bool operator!=(const Coordinate& other) const;
    void print(std::ostream& out) const;
private:
    int x, y;
};
```

不可变值类型，全部 `constexpr`。逻辑坐标满足：邻接是 `(±1, ±1)`，且 `x + y` 恒为偶数。

`CoordinateLess` 提供严格弱序，供 `std::set<Coordinate, CoordinateLess>` 使用——
**容器一律有序，不用 `unordered_map`，不用指针当键**，这是可复现性的前提之一。

`using Offset = Coordinate;` 只表示"方向偏移"这一语义。

### 2.4 `SymbolCounts`

七类符号的计数（四界 + 三物件），提供 `get`、`add`、`isAtLeast`。
金卡成本、目标计数、对手资源全用它，避免每处都扫描棋盘。

### 2.5 自由函数

```cpp
std::string_view toString(Symbol);
std::string_view toString(Kingdom);
std::string_view toString(Object);
Symbol symbolOf(Kingdom);
Symbol symbolOf(Object);
bool isKingdom(Symbol);
bool isObject(Symbol);
constexpr Offset offsetOf(CornerPosition);   // 角位置 → 方向偏移
constexpr CornerPosition opposite(CornerPosition);  // = 3 - p
int indexOf(CornerPosition);
```

`kAllCorners` 是四个角位置的常量数组，遍历角的时候用它，不写 `{0,1,2,3}`。

---

## 3. model —— 规则

### 3.1 卡：一个抽象基类，四个子类

| 类 | 字段 | 说明 |
|---|---|---|
| `Card`（抽象） | `id`, `corners[2][4]`, `points` | 三个字段，全进程唯一 |
| `ResourceCard` | `kingdom` | 资源卡，无成本、无额外分 |
| `StarterCard` | `frontPermanent` | 起始卡，正面额外给永久符号 |
| `GoldCard` | `kingdom`, `cost`, `scoring` | 金卡，要付成本，按 `GoldScoring` 计分 |

`Card` 的接口：

```cpp
int getId() const;
int getPoints() const;
Symbol getCorner(Side s, CornerPosition p) const;

virtual CardKind getKind() const = 0;
virtual std::optional<Kingdom> getKingdom() const = 0;   // 起始卡没有界
virtual std::vector<Symbol> getPermanent(Side s) const = 0;

virtual bool canPay(const SymbolCounts& visibleBefore) const;                  // 默认 true
virtual int placeScore(int coveredCorners, const SymbolCounts& visibleAfter) const; // 默认牌面点数

virtual void print(std::ostream& out) const;
```

**三个纯虚**：界、种类、永久符号——每个子类的答案都不一样。
**两个带默认实现**：支付与计分——资源卡和起始卡走默认，金卡覆盖。

`Card` 的拷贝构造被 `= delete`：

```cpp
Card(const Card&) = delete;
Card& operator=(const Card&) = delete;
```

理由：整份牌表在进程内只存在一份（`data::cards()`），棋盘、手牌、明置区都只存 `const Card*`。
禁止拷贝就从类型上杜绝了"复制一张牌导致 id 重复"。

**覆盖位不在 `Card` 上**，在 `PlacedCard` 上（见 3.4）。一张牌可以被放在两局里，覆盖状态是牌与位置的关系，不是牌自身的属性。

### 3.2 `Objective`：只存身份，不存规则

```cpp
class Objective {
public:
    Objective(int id, std::string name, int points);
    int getId() const;
    const std::string& getName() const;
    int getPoints() const;
    void print(std::ostream& out) const;
private:
    int id;
    std::string name;
    int points;
};
```

三个字段。图案、颜色、方向**不存在这里**，而是按 id 查表：

```cpp
struct ObjectiveShape {
    ObjectiveKind kind;
    Symbol first;
    Symbol second;
    Direction direction;
};

ObjectiveShape shapeOf(const Objective& objective);   // 16 个 case 的 switch
```

十六张目标卡（87–102）各有一个 case；未知 id 抛 `Exception("unknown objective id ...")`。
加一种新目标：改 `shapeOf` 一处 + 数据表一处，结构体不动。

### 3.3 `Deck`：牌堆（pile）

```cpp
class Deck {
public:
    Deck();
    Deck(std::vector<const Card*> cards, std::uint32_t seed);
    std::optional<const Card*> draw();
    bool isEmpty() const;
    int getSize() const;
    const Card* takeKingdom(Kingdom kingdom);   // 单人模式开局用
    void print(std::ostream& out) const;
private:
    std::vector<const Card*> cards;
};
```

- 构造时用种子做一次 Fisher–Yates 洗牌，之后**只从一端取**：这是 pile 语义。
- 洗牌不用 `std::shuffle`（算法实现定义），用 `std::mt19937` 加手写 Fisher–Yates，跨平台逐位一致。
- 洗牌结束后随机源就消失了：`Deck` 只剩一个 `std::vector`，没有隐藏的 RNG 状态。
- `takeKingdom` 是唯一能从中间取的操作，只给单人模式开局用（Tybor 的四个资源）。

### 3.4 `PlacedCard` 与 `Board`

```cpp
class PlacedCard {
public:
    PlacedCard(Coordinate position, const Card* card, Side side);
    Coordinate getPosition() const;
    const Card* getCard() const;
    Side getSide() const;
    bool isCovered(CornerPosition p) const;
    void markCovered(CornerPosition p);
private:
    Coordinate position;
    const Card* card;
    Side side;
    std::array<bool, 4> covered;    // 四个角是否被邻居压住
};
```

```cpp
class Board {
public:
    Board(const Card& starter, Side side);
    const PlacedCard* getPlacedCard(Coordinate c) const;
    bool isOccupied(Coordinate c) const;
    int getCoveredCount(Coordinate c) const;
    bool canPlace(const Card& card, Side side, Coordinate c) const;
    std::vector<Coordinate> getLegalPlacements(const Card& card, Side side) const;
    const SymbolCounts& getVisibleSymbols() const;
    const std::vector<PlacedCard>& getCards() const;
    const std::set<Coordinate, CoordinateLess>& getFrontier() const;
    int place(const Card& card, Side side, Coordinate c);
    void print(std::ostream& out) const;
private:
    void addAnchoredNeighbours(const PlacedCard& placed);
    std::vector<PlacedCard> cards;
    SymbolCounts visible;
    std::set<Coordinate, CoordinateLess> frontier;   // 缓存：有锚点的空格
};
```

三个字段，各自一件事：

| 字段 | 内容 | 为什么不现算 |
|---|---|---|
| `cards` | 已落的牌 | 这是真状态 |
| `visible` | 未被压住的符号计数 | 每次落子增量更新；目标计分要反复读它 |
| `frontier` | 至少有一个锚点的空格 | 唯一缓存的派生数据；否则每次找位置都要扫全盘 |

`place` 做三件事并返回被盖住的角数（金卡计分要用）：落牌 → 把四个邻居朝向本牌的那一角标为已覆盖 → 更新 `visible` 与 `frontier`。

**`canPlace` 的判据**：目标格为空、在 `frontier` 里，即至少有一个对角邻居、且该邻居朝向本格的角可见且未被覆盖。隐藏角不能当锚点，空角可以。

### 3.5 `Player`：纯状态容器

```cpp
class Player {
public:
    Player(std::string name, const Card& starter, Side starterSide);
    const std::string& getName() const;
    Board& getBoard();
    const Board& getBoard() const;
    int getHandSize() const;
    const Card* getHandCard(int index) const;
    const std::vector<const Card*>& getHand() const;
    void addToHand(const Card* card);
    const Card* takeFromHand(int index);
    void setSecretOptions(std::vector<const Objective*> options);
    const std::vector<const Objective*>& getSecretOptions() const;
    void chooseSecretObjective(int index);
    const Objective* getSecretObjective() const;
    int getScore() const;
    void addScore(int points);
private:
    std::string name;
    Board board;
    std::vector<const Card*> hand;
    std::vector<const Objective*> secretOptions;   // 两张候选
    const Objective* secretObjective;              // 选定的那张
    int score;
};
```

`Player` **没有任何规则判断**：它只回答"我有什么"。能不能放、放下去得几分，是 `Game` 与 `Board` 的事。

手牌用 `std::vector<const Card*>`：有序、可取中间某张（list 语义），与 `Deck` 的 pile 语义相反，这正是老师课上讲的两种结构在同一个项目里的对照。

### 3.6 `SoloOpponent`（Tybor）

```cpp
class SoloOpponent {
public:
    SoloOpponent();
    int getScore() const;
    int getResourceCount(Kingdom kingdom) const;
    bool canPay(const Card& card) const;
    void takeResource(Symbol kingdom);
    void addScore(int points);
private:
    SymbolCounts resources;
    int score;
};
```

只有资源与分数，没有棋盘、没有手牌。单人模式下 `Game` 在他回合自动行动（`tyborTurn`），玩家不需要等待输入。

### 3.7 `Game`：回合状态机

```cpp
static Game create(cards, objectives, names, seed);          // 多人
static Game createSolo(cards, objectives, name, seed);       // 单人
GameMode getMode() const;
const SoloOpponent* getSoloOpponent() const;                 // 多人时为空
int getSecretChooser() const;                                // -1 表示都选完了
void chooseSecretObjective(int optionIndex);
const std::vector<Player>& getPlayers() const;
int getCurrentPlayerIndex() const;
int getTurnIndex() const;
const std::array<const Card*, 4>& getCentre() const;
const std::vector<const Objective*>& getCommonObjectives() const;
const Deck& getResourceDeck() const;
const Deck& getGoldDeck() const;
TurnState getTurnState() const;        // Place / Draw
bool isFinished() const;
bool hasDrawSource() const;            // 牌堆和明置区都空了就没有可抽的
std::vector<std::string> getWinners() const;   // 并列时返回多个名字
std::vector<Coordinate> getLegalPlacements(int player, int hand, Side side) const;
void playCard(int player, int hand, Side side, Coordinate position);   // 抛 Exception
void drawCard(int player, DrawSource source);                          // 抛 Exception
```

字段 11 个：

```cpp
GameMode mode;
std::optional<SoloOpponent> solo;
std::vector<Player> players;
Deck resourceDeck;
Deck goldDeck;
std::array<const Card*, 4> centre;
std::vector<const Objective*> commonObjectives;
int turnIndex;
int lastTurnIndex;      // -1 表示终局尚未触发
TurnState turnState;
bool finished;
```

一次回合 = 落一张（`Place`）+ 抽一张（`Draw`），抽完换人。

**结束条件两个**：有人到 20 分；或者两副牌堆都空。
触发时记 `lastTurnIndex = (turnIndex / N) * N + 2N - 1`，让每人再走完一轮；`turnIndex > lastTurnIndex` 即 `isFinished()`。
`finish()` 只结算一次：两张公共目标 + 一张秘密目标。

私有 helper：

```cpp
Game();                       // 只有 create 能构造
void refillCentre();          // 开局面朝上的 4 张
void refillSlot(int slot);    // 补某一个明置槽（偶数槽资源、奇数槽金卡）
void advanceTurn();
void checkEndTrigger();
void finish();
void tyborTurn();
bool matchesObjective(const Card& card) const;
```

**`GameBuilder::build` 的发牌顺序**：洗两副牌 → 发起始卡 → 发手牌（2 资源 + 1 金）→ 铺明置区（2 + 2）→ 抽 2 张公共目标 → 每人发 2 张秘密目标候选 → 单人局再抽 4 张资源给自动机。这套顺序就是建局协议，只写在 `build()` 一处。

### 3.8 计分与方向的自由函数

```cpp
int scoreObjective(const Objective& objective, const Board& board);
int objectiveSum(const Board& board, const std::vector<const Objective*>& objectives);
int playerObjectiveScore(const Game& game, int playerIndex);
Symbol kingdomOf(const Card& card);
int runLength(const Board& board, Coordinate cell, Coordinate step, Symbol kingdom);
Coordinate lineStep(Direction direction);     // 斜线方向 → 步长
Coordinate elbowArms(Direction direction);    // L 形 → 两臂偏移
```

这七个函数是**唯一**的规则实现：评分、提示与面板都调用它们，不另写一份。

`scoreObjective` 按 `shapeOf(obj).kind` 分派到五族计分，全部读 `Board::getVisibleSymbols()`
——被压住的符号不计分：`Board::visible` 只在角未被压住时累加，计分读的就是可见符号本身。

---

## 4. control —— 输入层

```cpp
class Session {
public:
    Session();
    Phase getPhase() const;
    int getPlayerIndex() const;
    int getHandIndex() const;
    Side getSide() const;
    Coordinate getCursor() const;
    DrawSource getDrawSource() const;
    bool getHint() const;
    const Card* getFocusedCard(const Game& game) const;
    const Objective* getFocusedObjective(const Game& game) const;
    std::vector<Coordinate> getCandidates(const Game& game) const;
    void beginTurn(int playerIndex);
    std::string handleKey(char key, Game& game, Recorder& recorder);
private:
    void moveFocus(const Game& game, int delta);
    std::pair<const Card*, const Objective*> focusAt(const Game& game) const;
    std::string observeKey(char key, Game& game);
    std::string placeKey(char key, Game& game, Recorder& recorder);
    std::string drawKey(char key, Game& game, Recorder& recorder);
    std::string startPlacement(Game& game, int handIndex);
    void reanchor(const std::vector<Coordinate>& candidates);
    Phase phase;
    int playerIndex;
    int handIndex;
    Side side;
    int focus;
    Coordinate cursor;
    int sourceIndex;
    bool hint;
};
```

**八个字段，不存候选格**：`getCandidates(game)` 每次向 `Game` 现问。
候选集是派生数据，存一份就多一处可能过期的状态。

`handleKey` 是三层结构（**按状态分表**）：

```
全局键      'h' 提示开关
秘密目标闸  game.getSecretChooser() >= 0 时只有 '1' / '2' 有效
switch (phase)
  Observe : 方向键移动焦点 · 'r' 翻面 · '1'–'3' 开始放牌
  Place   : 方向键在候选里跳 · 'r' 翻面并重置光标 · 空格确认 · 'w' 返回
  Draw    : 方向键轮换六个来源 · 空格抽牌
```

三个不变量：

1. **光标永远在合法格上**——只在 `getCandidates` 的返回值里移动，翻面后由 `reanchor` 兜住。
2. **阶段永远与画面一致**——`phase` 是唯一权威，`view` 只读它。
3. **无意义的键什么都不做**——返回空串表示成功，非空表示状态栏要显示的文字。

---

## 5. record —— 可复现

```cpp
class Recorder {
public:
    explicit Recorder(std::uint32_t seed, std::vector<std::string> players = {});
    void recordPlay(int player, int handIndex, Side side, Coordinate position);
    void recordDraw(int player, DrawSource source);
    void recordChoice(int optionIndex);
    const std::vector<std::string>& getLines() const;
    bool save(const std::string& path) const;
};
bool loadActions(const std::string& path, std::uint32_t& seed,
                 std::vector<std::string>& lines, std::vector<std::string>* players = nullptr);
std::string applyActions(Game& game, const std::vector<std::string>& lines);
```

日志格式每行一条。多人对局在种子行后按座位顺序写 `player <name>`，旧单人日志仍可读取。

```
seed 12345
choose 0
play 0 1 F 2 4
draw 0 5
```

重放**不做决策**，只把动作重放一遍。同种子 + 同动作序列 → 逐字相同的结果，
这是回放与回归验证的基础。

---

## 6. library —— 组合根

```cpp
class CardLibrary {
public:
    static CardLibrary& getInstance();
    const std::vector<std::unique_ptr<Card>>& getCards() const;
    const std::vector<Objective>& getObjectives() const;
private:
    CardLibrary();
    CardLibrary(const CardLibrary&) = delete;
    CardLibrary& operator=(const CardLibrary&) = delete;
};
```

单例，提供全进程共享的 86 张游戏牌与 16 个目标。
`GameBuilder` 收下它的表——**`model` 不直接认识 `data`**，测试可以传一小份自造牌表。

---

## 7. main 与游戏入口

`main.cpp` 按第一个参数分派：

| 参数 | 行为 |
|---|---|
| （无） | 主界面，可选择单人、同机多人、创建房间或加入房间 |
| `solo` / `multi` | 直接启动单人局或两人热座 |
| `host SEATS NAME [PORT]` | 主机监听并作为第一位玩家参赛 |
| `join IPv4 NAME [PORT]` | 远程座位加入房间 |
| `dump` | 自动下完一局并把动作日志写到 `replay.txt` |
| `replay` | 读 `replay.txt` 重放，打印谁赢 |
| `frame` / `frame menu` | 输出棋盘或主菜单布局，用于截图与版面检查 |
| `glyphs` | 打印符号表（调试用） |

`tools/` 下面还有一个独立的游戏入口，其余是数据生成与渲染原型。

| 程序 | 用途 |
|---|---|
| `multi.exe` | 四人局自动对局 |

---

## 8. 必须记牢的不变量

1. **坐标**：邻接 `(±1, ±1)`，`x + y` 恒偶；两张相邻牌共享恰好一个角格。
2. **覆盖**：位在 `PlacedCard`，单调增加，从不撤销；新牌四角初始未覆盖。
3. **唯一性**：`Card` 对象全进程一份，一律 `const Card*`；`Card` 禁止拷贝。
4. **随机**：只有 `Deck` 构造时的种子，自己实现 Fisher–Yates；不用 `std::shuffle`、不用 `unordered_map`、不用指针作键。
5. **错误**：数据错误抛 `Exception`；玩家错误返回 `std::string`；内部不写防御性检查。
6. **建局顺序**：`GameBuilder::build` 依次洗牌、发起始卡、发手牌、铺明置区、抽公共目标、发秘密目标候选；顺序即协议，只在一处实现。

---

## 9. 三条设计原则

**一个概念一处实现。** 斜线怎么走、一张牌属于哪个界、三张目标怎么求和，都只有一处代码。
前面有过两次教训：`diagonalRuns` 和 `recommend.cpp` 各写一遍斜线，两边一起错；
`scoreObjective` 与 `partialOf` 各一套分派，加一族就漏一处。

**少变量，多接口。** `Session` 不存候选格，`Board` 只缓存一个 `frontier`，
`Deck` 洗完之后不保留随机状态。能现算的不存，存了就必须保证它永远正确。

**错误分两类。** 数据错误（牌表坏、目标 id 未知）是程序员的问题，抛异常，
在最外层统一打印并退出；玩家操作错误（付不起、位置不合法）是使用者的日常，
返回字符串，由输入层显示在状态栏。

---

## 10. 课堂概念的对应

**Adapter（适配器）。** `Session::handleKey(char, Game&, Recorder&)` 就是适配器：
把终端的一个字符翻译成一次领域调用，自身不实现规则，只做翻译与守卫。
再往下一层，`view` 的 `Terminal::readKey` 把 Win32 方向键码翻译成 `'U' 'D' 'L' 'R'`。
两层适配器：硬件 → 字符 → 领域动作。

**Pile 与 List。** `Deck` 是 pile：接口只有 `draw()`（从一端取）、`isEmpty()`、`getSize()`。
`Player::hand` 是 list：`getHandCard(i)`、`takeFromHand(i)` 可以从中间取。
`Deck` 内部虽然用 `std::vector` 存，但**接口刻意做成 pile**，因为规则只允许从顶上摸；
暴露成 list 就等于让"从牌堆中间抽一张"这种非法操作变得可能。
唯一的例外是 `takeKingdom`，只给单人模式开局用。

**私有继承。** 项目里**没有用**，这是有意的。唯一一处继承是 `ResourceCard : public Card`，
公有继承 + 抽象基类 + 多态替换。私有继承的语义是"用基类的实现构造自己"，
等价于组合且更隐蔽；我们所有复用点都是"拥有一个"（`Player` 拥有 `Board`，`Game` 拥有 `Player`），
所以一律用组合。

---

## 11. 维护导航：改什么去哪

| 想改的东西 | 去哪 |
|---|---|
| 卡牌数值、目标卡内容 | `assets/data.json` → 跑 `tools/gen_data.py` → `data.hpp` |
| 目标卡的图案、颜色、方向 | `shapeOf()`（`src/model.cpp`） |
| 某族目标怎么算分 | `scoreObjective` 里对应的静态函数 |
| 邻接规则、可落子判据 | `Board::canPlace` / `Board::place` |
| 回合流程、结束条件 | `Game::advanceTurn` / `checkEndTrigger` / `finish` |
| 单人自动机的行动 | `Game::tyborTurn` |
| 按键行为 | `src/control.cpp` 的 `observeKey` / `placeKey` / `drawKey` |
| 开局发牌顺序 | `GameBuilder::build` |
| 日志格式 | `record.cpp` 的读写两侧（必须同步改） |
| 符号、界的取值 | `types.hpp` 枚举（**改了会影响所有位运算与数组下标**） |

---

## 12. 范围与验证

当前版本提供单人（Tybor 自动机）、2–4 人热座及 LAN 对局。主机保有完整规则状态，
只向当前座位发送私有画面。`Session` 路由输入，`Recorder` 按序保留成功执行的动作。
`bin\codex.exe replay` 从日志重建对局，`bin\codex.exe frame` 可检查棋盘布局。
已用回环地址完成两人、三人和四人联机对局及回放，详见[实现说明书](CODE_DESIGN.md)。
