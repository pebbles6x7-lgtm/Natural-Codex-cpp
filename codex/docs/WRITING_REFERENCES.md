# 设计报告写作参考

这份笔记记录打磨 `报告/Codex-Naturalis-设计报告.md` 时参考的规则书、游戏设计文档与写作建议。它面向报告写作，不是游戏规则或代码依据；报告中的事实仍以当前代码和 `DESIGN.md`、`RULES_SPEC.md` 为准。

以下内容是对来源观点的提炼，不是原文摘录。

## 参考来源

### 规则书的结构与语气

- Jamey Stegmaier, [What Makes a Great Rulebook?](https://stonemaiergames.com/what-makes-a-great-rulebook/), Stonemaier Games, 2025.
  - 规则书通常按“概览与目标 → 组件 → 准备 → 回合流程 → 细节 → 终局”的顺序展开，读者需要先知道自己在玩什么，再进入细节。
  - 用“你”直接对读者说话，比始终用“玩家应当……”更容易读下去。
  - 规则书的长度应跟游戏复杂度相称；每个概念只承担它真正带来的乐趣，不为复杂而复杂。
  - 通过盲测检查读者能否自己找到答案；读不懂时，优先调整顺序和表达，而不是加更多规则。
- [The Stonemaier Games Style Guide](https://stonemaiergames.com/the-stonemaier-games-style-guide/), Stonemaier Games, 2019.
  - 主动语态、直接称呼读者，例如用“你把资源放到板上”而不是“资源被玩家放置到板上”。
  - 先介绍术语，再使用术语；同一份文档中保持统一的名称。
  - 有先后顺序的内容用编号步骤，没有顺序的内容才用列表。
  - 少用加粗、斜体和“应当记住”之类提示；需要读者记住的东西应该直接出现在流程里。
- Kamila Zielińska-Nowak, [Wzorzec gatunkowy instrukcji gry planszowej](https://www.ceeol.com/search/article-detail?id=1289759), *Homo Ludens* 16, 2023.
  - 桌游说明书通常采用第二人称与祈使句，作者像是在带一位新玩家入门，而不是写一份冷冰冰的规范。

### 游戏设计文档的写法

- [How to write a game design document — with examples and template](https://www.gitbook.com/blog/how-to-write-a-game-design-document), GitBook Blog.
  - 从整体到局部：先说明玩家在做什么、游戏如何运转，再拆到系统和实现。
  - 清晰、简洁。短段落和明确的小标题帮助读者找到信息，而不是堆叠术语。
- [CS/INFO 4152 Advanced Topics in Computer Game Development: Assignment 3](https://www.cs.cornell.edu/courses/cs4152/2019sp/assignments/assignment3.php), Cornell University.
  - 写作应当直接、清楚、短促有力；句子可以短，但必须能独立表达完整意思。
  - 尽量少用项目符号；能用连贯段落说明的内容，不要拆成清单。
- [CMS.608 Game Design, Lecture 20 transcript](https://ocw.mit.edu/courses/cms-608-game-design-fall-2010/mitcms_608f10lec20_transcript.pdf), MIT OpenCourseWare.
  - 规则说明里，第二人称和主动语态比第三人称被动句更好读。
- [Rulebooks, in Graphic Design for Board Games](https://www.taylorfrancis.com/chapters/mono/10.1201/9781003453772-8/rulebooks-daniel-solis?context=ubx), Daniel Solis, Taylor & Francis, 2024.
  - 规则书既是学习入口，也是游戏中查找答案的工具；视觉安排与文字结构同样服务于这两个目的。

## 本报告的写作准则

1. **先让读者看见游戏，再看见类。** 每章先回答“玩家或系统在这里做什么”，然后才落到类名、方法和数据。模型章节尤其如此：先描述一张牌是什么、在场上发生什么，再说明谁来保存它。
2. **正文承担叙述，表格承担比较。** 只保留确实需要并排比较字段、取值或关系的表；不把“完成了什么”做成完成清单，也不把“C++17、主动抛出异常”这类一句话约束拆成表格。
3. **一段一个论点。** 段首直接说清这一段要讲什么，后面用操作、类或代码证据支撑它。避免先列一串现象再让读者自己总结。
4. **少用“通过……实现”“本项目……”串联的翻译腔。** 优先使用具体动词和短句，例如“棋盘把新符号累加进去”，而不是“棋盘通过增量方式完成了符号的维护”。
5. **术语先定义后使用。** 中文术语与代码标识符保持一致；第一次出现时给出精确含义，之后不随意换用近义词。
6. **该给图的地方给图。** 版面布局、操作流程、对象关系和状态变化更适合用截图或示意图表达。正文用“（见图一）”引用，图下写“图一：……”说明读者应该看什么；不为已经有表格或一句话能说清的内容硬配图。
7. **编号步骤只给有顺序的流程。** 没有顺序的说明用段落或短列表；如果拆成多条，确保每条都是读者能直接执行或理解的动作。
8. **每章以可扩展性收束。** 模型与架构章节的最后一节说明新增一个概念要改哪几处、哪些接口保持不动，让设计有可演化的证据。

## 修改报告时的自检

- 这一节的表格，如果改成两句话会丢信息吗？不会就删掉。
- 这一段的开头，是否直接说出了结论或读者要做的事？
- 是否堆了太多“已实现”“完成了”的条目？把结果写进游戏流程和课堂演示会讲的场景里。
- 代码名、数字、行为是否与当前源码一致？
- 图号是否被正文引用，图题是否说明了图片要展示的内容？
