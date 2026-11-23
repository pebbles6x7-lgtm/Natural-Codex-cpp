# Codex Naturalis 类清单

对应 `skeleton/include/` 下的五个头文件。行数以当前文件为准。

## 目录

```
Projet/
  assets/
    data.json          原始卡牌数据（只用于重新生成，程序不读）
    cards/*.png        117 张卡面，留给图形界面用
  docs/                这份文档和规则规格
  skeleton/include/
    types.hpp          值类型和异常
    model.hpp          逻辑层
    control.hpp        输入层
    view.hpp           渲染层
    data.hpp           编译进来的卡表，生成产物
  tools/
    gen_data.py        从 assets/data.json 生成 data.hpp
```

依赖是单向的：

```
types  ←  model  ←  control  ←  view
           ↑
         data（只被 main 使用）
```

`types.hpp` 不 include 任何项目内的东西，`model.hpp` 只 include `types.hpp`。

## 类清单

| 类 | 文件 | 私有状态 | 公开方法 | 职责 |
|---|---|---|---|---|
| `Exception` | types | 1 | 2 | 承载错误消息 |
| `Coordinate` | types | 2 | 5 | 大格坐标 |
| `SymbolCounts` | types | 1 | 5 | 四界三物品的计数，一个扁平数组 |
| `Card` | model | 3 | 6 | 两面的四个角加分值，其余交给子类 |
| `ResourceCard` | model | 1 | 4 | 资源卡，持有界 |
| `StarterCard` | model | 1 | 4 | 起始卡，持有正面永久资源 |
| `GoldCard` | model | 3 | 9 | 金卡，持有界、成本、计分类型 |
| `Objective` | model | 6 | 7 | 目标卡的身份、分值、计分规则 |
| `Deck` | model | 1 | 3 | 一个牌堆的剩余顺序 |
| `PlacedCard` | model | 4 | 6 | 一次放置的实例 |
| `Board` | model | 3 | 11 | 一个玩家的盘，外加候选集缓存 |
| `Player` | model | 6 | 15 | 一个玩家 |
| `SoloOpponent` | model | 2 | 7 | Tybor：资源堆和分数，没有棋盘 |
| `Game` | model | 11 | 19 | 一局 |
| `CardLibrary` | library | 0 | 4 | 单例，卡表的唯一入口 |
| `Session` | control | 5 | 7 | 输入阶段和光标 |
| `Canvas` | view | 4 | 8 | 字符缓冲 |
| `Terminal` | view | 1 | 5 | 终端输入输出 |

## 职责分层

把「谁拥有什么、回答什么问题」摊开，是这四个：

| 层 | 拥有什么 | 回答什么问题 | 不知道什么 |
|---|---|---|---|
| `Deck` | 剩余顺序 | 下一张是谁 | 牌长什么样、谁在用它 |
| `Board` | 位置到牌的映射 | 这里能不能放、放上去压住谁 | 谁的盘、轮到谁 |
| `Player` | 盘、手牌、秘密目标、分数 | 这个人的私有状态是什么 | 自己排第几、现在轮到谁 |
| `Game` | 玩家组、两个牌堆、中央、四张目标 | 现在轮到谁、这一步合不合法 | 怎么显示、谁来按键 |

围绕这张表有四条要点。

一，`Deck` 存的是指针的顺序，不是卡牌本体。卡牌定义在 `data.hpp` 的静态表里，全程序一份，地址不变。牌从牌堆到手牌再到棋盘，一直是同一批对象，搬家的是指针。所以重放不需要复制卡牌，`Game` 整体拷贝也不会重造 86 个对象。

二，`Board` 的邻接关系是坐标的函数，不是数据。`p` 和 `p + o(d)` 相邻，四条边全部由 `o(1..4)` 决定，与场上有什么牌无关。所以图是隐式的，每张牌最多四个邻居，靠坐标算，不靠存。用显式邻接表会多出「边与节点同步」这条不变式，还要在序列化时存一份可以重算的边。同理不适用堆：棋盘上的牌没有优先级，堆查不了「(3,-1) 上有没有牌」。

三，`Player` 必须持有手牌。手牌每人一份、每回合变动、顺序有意义，挂在玩家身上最自然。挂到 `Game` 上会变成 `vector<vector<const Card*>>`，玩家下标和手牌下标要手工对齐。

四，回合控制不属于 `Player`。`Game` 用 `turnIndex` 判断该接受谁的操作。`Player` 不知道自己排第几，也不知道现在轮到谁，否则每个玩家对象都持有一份「我是不是当前」的状态，回合切换要更新所有人，又是一份会不同步的数据。

## 逐个说明

### Exception

状态：一条字符串。

`Exception(std::string)`、`getInfo()`。

只在数据非法时抛：编号重复、字段越界、参数越界。玩家动作不合法不走这里。

### Coordinate

状态：`x`、`y` 两个 int。

支持 `operator+`、`operator==`、`operator<`（给 `std::map` 用）。

相邻的定义在自由函数里：`offsetOf` 给出四个方向的偏移，都是 `(±1, ±1)`。

### SymbolCounts

状态：`std::array<int,4> kingdoms`、`std::array<int,3> objects`。

`of(Kingdom)`、`of(Object)`、`add(Symbol, n)`、`contains(required)`、`operator+`。

`contains` 是金卡门槛的唯一实现。`add` 的 `n` 可以为负，用于扣减被覆盖的角。

### Card 及其三个子类

`Card` 是抽象基类，只有三个状态：编号、两面的四个角、分值。

四个角存成 `std::array<std::array<Symbol, 4>, 2>`，外面一维是面，里面一维是角。
界、永久资源都下放到用得上的子类：资源卡和金卡各存一个界，起始卡存一份正面永久资源。

三个纯虚函数：`getKind()`、`getKingdom()`、`getPermanent(Side)`。

两个虚函数：

| 虚函数 | 基类默认 | `GoldCard` 重写 |
|---|---|---|
| `canPay(const SymbolCounts&)` | 恒真 | 检查成本是否被现有资源覆盖 |
| `placeScore(int, const SymbolCounts&)` | 恒 0 | 按 `getScoring()` 分三种：固定分、每覆盖角、每物品 |

`ResourceCard` 和 `StarterCard` 不重写，只转发构造参数。

三个子类都调用基类构造函数并固定 `kind`，所以构造参数比基类少一个。

拷贝构造和赋值在基类里 `= delete`。有虚函数就按指针用，切片比禁用拷贝更危险。

两个自由函数留在外面：

| 函数 | 作用 |
|---|---|
| `symbolsOf(const Card&, Side)` | 该面四个角加永久资源 |

合并之后，`Game::create` 的参数是 `const std::vector<std::unique_ptr<Card>>&`。有虚函数就不能按值存进 vector，否则切片。

### Objective

状态：编号、名字、分值。

图案、方向、颜色都不在类里。`scoreObjective` 按编号查表，八个连缀类走词和颜色，八个计数类走累加。

### Deck

状态：一个 `std::vector<const Card*>`。

构造时用种子洗牌，之后只减不增。`draw()` 返回 `std::optional<const Card*>`，空堆给 `nullopt`。

洗牌自己实现 Fisher–Yates 配线性同余，不用 `std::shuffle`，为了跨标准库可复现。

### PlacedCard

状态：位置、牌指针、朝上的面、四个覆盖位。

落子顺序不存字段，等于它在 `Board::cards` 里的下标。没有删除操作，下标恒定。

`isCovered(CornerPosition)` 读位，`markCovered(CornerPosition)` 只给 `Board` 用。

覆盖位属于这个实例，不属于 `Card`。`Card` 在整个程序里只有一份，被牌堆、手牌、棋盘同时引用，不能携带任何某个棋盘上的事实。

### Board

状态：`std::vector<PlacedCard>`、`SymbolCounts visible`、`std::set<Coordinate> frontier`。

`visible` 是缓存，唯一一处刻意的冗余，用调试期的全量重算校验。

| 方法 | 说明 |
|---|---|
| `getPlacedCard(c)` | 线性扫描，无牌返回空指针 |
| `isOccupied(c)` | `at(c) != nullptr` |
| `isCovered(c, p)` | 读那张牌的覆盖位 |
| `getCoveredCount(c)` | 落在这里能压住几个角，隐藏角不算 |
| `canPlace(card, side, c)` | 空格、至少一个锚点、金卡门槛 |
| `getLegalPlacements(card, side)` | 遍历 `frontier`，再按金卡门槛过滤 |
| `getFrontier()` | 候选集，只读 |
| `getVisibleSymbols()` | 返回缓存，O(1) |
| `getCards()` | 按落子顺序 |
| `place(card, side, c)` | 唯一写入口 |

不变式：

`cards_[0]` 是起始卡，位置 `(0,0)`，序号 0。

所有位置的 `x + y` 同奇偶。每一步的 `Δ(x+y)` 只能取 `−2, 0, +2`。

覆盖只增不减，因为只允许加牌，没有移除。

`place` 的增量逻辑：对每个存在的邻居，置它的朝向角覆盖位并从 `visible` 扣掉该角符号；再把新牌的四个角和永久资源加上。常数时间，不扫描。

调试期可以全量重算 `visible` 与缓存比对。

`frontier` 是另一个缓存：空格且至少有一个可见角锚定的位置。落子时从集合里删掉被占的
格子，再把新牌四个方向上「空格且角非隐藏」的邻居插进去。

它不需要全局重建，因为空位的锚点不可能被覆盖影响：一个空位 `q` 的锚点来自邻居朝向
`q` 的角，而要覆盖那个角，唯一的覆盖位置就是 `q` 自己，`q` 是空的所以那个角必然可见。

于是 `getLegalPlacements` 的复杂度从「牌数平方」降到候选集大小，四十张牌时大约二十。

### Player

状态：名字、盘、手牌、秘密目标指针、分数。

手牌接口是四个方法：`handSize`、`handCard`、`addToHand`、`takeFromHand`，不暴露内部容器。

秘密目标是聚合，指向数据表里的对象，玩家不拥有它。每人先拿两张候选，
开局由本人挑一张留下；没挑之前 `getSecretChooser()` 指着他，输入层只认 1 和 2。

### Game

状态：玩家数组、资源堆、金卡堆、中央四张、公共目标、当前回合、回合阶段、两个标志。

| 方法 | 说明 |
|---|---|
| `create(cards, objectives, names, seed)` | 唯一构造入口，数据由调用方传入 |
| `createSolo(cards, objectives, name, seed)` | 单人：建局后再抽四张资源牌给 Tybor |
| `getSecretChooser()` / `chooseSecretObjective(i)` | 还没挑秘密目标的人，和挑的动作 |
| `getMode()` / `getSoloOpponent()` | 多人还是单人，单人才有对手 |
| `hasDrawSource()` | 还有没有牌可抽，用来判终局 |
| `getCurrentPlayerIndex()` | 当前是谁 |
| `getCentre()` / `getCentreCard(source)` | 中央四张，索引用 `centreCard` 封住 |
| `getResourceDeck()` / `getGoldDeck()` | 只读引用 |
| `getTurnState()` | `Place` 或 `Draw` |
| `getLegalPlacements(pi, hi, side)` | 转发到对应玩家的盘 |
| `playCard(...)` | 校验后落子并结算，返回错误文本 |
| `drawCard(...)` | 校验后取牌并补位，返回错误文本 |

`create` 的顺序固定：洗两个堆、抽中央、发手牌、抽公共目标、发秘密目标。顺序反过来牌会重复。

`playCard` 的顺序固定：用放置前的资源判门槛、落子、用落子后的资源算即时得分。

`Game` 可拷贝。环境克隆和重放都依赖这条。

### SoloOpponent

只有两个字段：四堆资源的计数和分数。没有棋盘、没有手牌，资源只增不减。

| 方法 | 说明 |
|---|---|
| `canPay(card)` | 转发到 `Card::canPay`，用他的资源堆判断 |
| `takeResource(symbol)` | 收下一张面朝下的牌 |
| `addScore(points)` | 金卡被丢掉时的直接得分，或难度给的起始分 |

他的回合在两列中央牌上各做一次判定，第一条成立的就执行，见 `docs/RULES_SPEC.md` §9.2。

### Session

状态：阶段、当前玩家、选中的手牌下标、选中的面、观察焦点、落子光标、抽牌来源。

三个阶段：`Observe` 方向键在「手牌、中央、盘面、目标」里移动焦点；`Place` 方向键在候选
位置之间跳；`Draw` 方向键在四个明置槽和两个牌堆之间选。

`handleKey(char, Game&)` 是唯一的动作入口，返回空字符串表示无事，否则是状态栏提示。

候选位置不存字段，`getCandidates(game)` 现问 `Game`。落子光标只在候选集合里移动，
所以走不到非法格。

### Canvas

状态：宽、高、字符数组、颜色数组。

`put`、`fill`、`at`、`colorAt`、`toAnsi(previous)`。

越界写入自动裁剪，不抛异常。

### Terminal

状态：上一帧的画布。

`columns`、`rows`、`readKey`、`draw`、`restore`。

`readKey` 返回单个 `char`，方向键映射成 `w a s d`。

## 自由函数

| 函数 | 所在 | 作用 |
|---|---|---|
| `isKingdom` `isObject` `toString` | types | 符号查询 |
| `indexOf` `offsetOf` `opposite` | types | 角与方向的换算 |
| `symbolsOf` | model | 一张牌某一面的符号统计 |
| `scoreObjective` | model | 一张目标卡在某个盘面上的得分 |
| `applyActions` | record | 把整份动作日志重放到一局上 |
| `scoreObjective` | model | 目标卡计分 |
| `render` | view | 把一局画进画布 |

## 已定的设计决定

| 决定 | 结论 |
|---|---|
| 卡牌归属 | 编译进程序的静态表，全项目一份，所有地方存 `const Card*` |
| 卡牌继承 | `Card` 抽象，三个子类；基类只留角与分值，界和永久资源下放 |
| 计分类型 | `GoldScoring` 五值枚举，把「计分方式」和「计哪个物品」合成一个字段 |
| 覆盖状态存哪 | `PlacedCard` 上四个位，不进 `Card` |
| 候选位置 | `Board` 维护 `frontier` 集合，落子时增量更新，查询线性于周长 |
| 单例 | 只有 `CardLibrary`，只出现在装配层，`Game` 仍收数据参数 |
| 打印 | `Card::print` 是虚函数，`GoldCard` 重写时先调基类再补自己的字段 |
| 覆盖如何判 | 只增不减，新牌置邻居的位，新牌四角初始未覆盖 |
| 相邻判据 | 坐标差 `(±1,±1)`，等价于两牌共享一个角 |
| 隐藏角 | 不能作锚点，被压住时不产生符号变化，金卡也不计这个角 |
| 目标卡参数 | 不进类，集中在 `scoreObjective` 按编号查表 |
| 容器 | 逻辑层只用 `std::vector` 和有序 `std::map`，不用 `unordered_map` |
| 随机 | 只有 `Deck` 构造用种子，自己实现打乱，跨平台可复现 |
| 错误 | 数据错误抛 `Exception`，玩家动作错误返回字符串 |
| 界面依赖 | 逻辑层不 include 任何渲染头文件 |

## 还没定

87 到 94 八张目标卡的词和颜色表，需要对着实体卡面确认。

`Game::create` 的玩家参数形态：现在只收名字，起始卡和颜色怎么分配还没定。

动作日志的文本格式和状态摘要函数，做重放和训练时再加。

单人模式尚未设计。

图形界面尚未设计。
