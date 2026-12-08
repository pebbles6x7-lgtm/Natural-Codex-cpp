# Codex Naturalis 演示视频脚本

建议成片 **5 分 30 秒**。镜头说明用中文，旁白提供英文录音稿。用两个桌面游戏窗口分别演示主机和客户端，房间内输入 **Alice** 和 **Bob**。主机和客户端使用同一份编译结果。

## 录制前准备

在仓库根目录执行以下命令。编译完成后启动两次 `.\bin\codex-desktop.exe`，并排摆放两个窗口。

```powershell
cd codex
.\build.bat
```

提前录好两人联机对局的终局画面。实拍时可剪掉中间回合，保留开局、换人和终局片段。若同机演示，旁白可以说明使用回环地址。若使用两台电脑，在客户端输入主机的局域网 IPv4 地址。

## 分镜与旁白

| 时间 | 画面和操作 | 英文旁白 |
|---|---|---|
| 0:00–0:25 | 打开 `.\bin\codex-desktop.exe`。停留在主菜单，让观众看清单人、同机多人、创建房间和加入房间。 | “This is our C++17 board-game project for LO02. The start screen offers solo play, pass-and-play, and a LAN room for up to four players.” |
| 0:25–1:00 | 点击 **Solo expedition**，选一张秘密目标卡片。依次指向棋盘、中央牌区、手牌区和右侧操作区。 | “A match begins with a private objective choice. The board, market, and hand each have their own area. The action panel changes with the phase of the turn.” |
| 1:00–1:30 | 回到菜单，点击 **Pass & play**，选择两人。确认第一位玩家的交接屏，选目标后停在第二位玩家的交接屏。 | “In pass-and-play, the handover screen covers the previous private view. The next player confirms before revealing their own cards or objective choices.” |
| 1:30–2:20 | 左边点击 **Host a LAN room**，选择两人，名字填 `Alice`，保留端口。右边点击 **Join a LAN room**，地址填 `127.0.0.1`，名字填 `Bob`。录下大厅从 `1/2` 到 `2/2`。 | “Alice hosts a room, and Bob joins using the host address and port. Both views are shown side by side on this computer. On a LAN, Bob enters Alice's LAN IPv4 address instead of the loopback address.” |
| 2:20–3:30 | Alice 选秘密目标时，右边停留在等待和比分画面。Bob 选完后展示 Alice 第一个回合。点击手牌，用方向按钮移动，点击 **Place card**。点市场卡片或牌堆，再点击 **Draw card**，展示 Bob 接手。 | “The host owns the rules and the full state. Only the active seat gets its private view. The other seat gets a waiting screen with public scores. A turn consists of a legal placement followed by a draw. Once Alice draws, Bob's controls become active.” |
| 3:30–4:05 | 切到已完成的两人对局。左右并排给出一致的比分和赢家。退出后在主机窗口执行 `.\bin\codex.exe replay`，显示重建的结果。 | “Both players receive the same final scores, including shared wins when scores tie. The host records the game seed, seat order, and accepted actions so the match can be rebuilt with the replay command.” |
| 4:05–5:10 | 切到 [UML 类图](CODE_DESIGN_UML.svg)。先圈出 `Session → Game`，再指向 `LanRoom`、`Canvas`、`Recorder`。可切到 `main.cpp` 的 `play` 循环短暂停留。 | “The model applies placement, scoring, and turn rules. The session translates input into model actions. The canvas draws the view, and the LAN room routes that view to the matching seat. The recorder stores accepted actions. The same model supports all three game modes.” |
| 5:10–5:30 | 回到主菜单，字幕写 `C++17 · Solo · Pass-and-play · LAN`，收尾。 | “The resulting application supports solo play, local multiplayer, and LAN multiplayer through one rules engine. The design report describes the class relationships and the message flow.” |

## 同机双窗口的命令行备用操作

```powershell
# Alice 窗口
.\bin\codex.exe host 2 Alice

# Bob 窗口
.\bin\codex.exe join 127.0.0.1 Bob
```

如果录制时牌面条件使当前卡不能正面放置，用 `r` 翻面后重新选择。录到终局时先保留双方比分画面，再按 `Q` 退出。回放命令在主机写出 `replay.txt` 的目录执行。
