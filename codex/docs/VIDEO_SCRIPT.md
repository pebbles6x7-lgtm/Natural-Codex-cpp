# 演示视频脚本

录制方式：Windows Terminal 或 PowerShell，字号放大到 20 以上，窗口 120×32。
文中时长按 10 分钟上限分配。所有讲解用英文，命令逐字敲。

## 准备

在仓库根目录执行以下命令，编译出单文件可执行程序：

```
cd codex
build.bat
```

确认 `bin\codex.exe` 存在。清空 `replay.txt`，避免旧日志干扰演示。

## 分镜

| 时间 | 画面与动作 | 旁白 |
|---|---|---|
| 0:00-0:40 | 展示目录结构：`types/model/control/view` 四层、`library` 装配、`data` 生成。 | "Four layers, one direction of dependency: the model never knows the renderer, the controller never stores the game." |
| 0:40-1:40 | 启动 `bin\codex.exe`，主菜单选 2，两个名字。停在第一位玩家的秘密目标选择。 | "The start screen offers solo play, pass-and-play for two to four players, and a LAN room. Each player first picks one of two secret objectives." |
| 1:40-3:20 | 方向键巡视棋盘，`1` 选手牌，`r` 翻面，黄框是提示，空格落子；再抽牌。展示右侧面板的分数、符号统计、目标进度条。 | "The yellow box is the hint: it comes from the same scoring code as the panel. Placing a card covers its neighbours' corners, and covered symbols stop counting." |
| 3:20-4:20 | 展示交接屏，切到第二位玩家。 | "In pass-and-play the handover screen hides the previous player's hand and secret objective." |
| 4:20-5:10 | 回到菜单选 1（单人），对 Tybor 走两三个回合，指出 `tybor` 一行与资源堆。 | "Against the automa, Tybor gains a card per round from the two market columns. He has no board." |
| 5:10-6:10 | 退出，执行 `bin\codex.exe text alice`，用 `v`、`1`、`p 1 1`、`d 2` 走一回合。 | "The same game has a plain text front end. It reads one command per line and prints the state as text." |
| 6:10-7:10 | 执行 `bin\codex.exe dump`，打开 `replay.txt` 展示 `seed` 与命令序列；执行 `bin\codex.exe replay`。 | "A game is reproducible: the log stores the seed and the commands, and replay rebuilds the same match." |
| 7:10-8:10 | 打开 `docs/DESIGN.md`，翻过章节，停在类图与演化表。 | "The design document explains every class: its attributes, why those types, who owns its lifecycle, and what changes when a feature is added." |
| 8:10-9:20 | 展示 `docs/CLASS_DESIGN.md` 的分层与 `recommend.cpp` 的权重表；打开 `versus.cpp` 的一行输出。 | "The strategy layer is separate from the rules: it only reads the public model interface and a table of weights." |
| 9:20-10:00 | 回到终端，说明未完成项：局域网只在回环地址上测试过，单人难度档位未实现。 | "LAN play is implemented and tested on the loopback address; solo difficulty levels are not implemented." |

## 注意

- 全程英文，命令原样敲出，不要念代码。
- 演示局域网时另开一个终端，主机 `Host`、客机 `Join`，地址填 `127.0.0.1`。
- 单人模式开局选难度（简单 / 标准 / 困难），终局界面会先要求声明精灵卡算作哪个界。
- 录完检查体积：1920×1080、30 帧、10 分钟内一般不超过 60 MB。
