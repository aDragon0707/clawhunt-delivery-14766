# 作品来源与复核

赛道、海面、车身、灯塔、航标门、雨丝和字形都由本题的 C++ 程序生成。场景中没有加载外部图像、字体、动画、音视频、车模或网络资源。关卡只负责启动和加载驾驶参数。观察画面时应进入游戏。

## 按对象查来源

| 材料 | 制作入口 | 复核方法 |
|---|---|---|
| 题目和要求 | [原始需求](Task/Original.md)、[需求对照](Task/Traceability.md) | 按 B01–B09 对照，可与参考实现分发给不同评审角色。未收录平台页面或对话。 |
| 闭环路线和图形 | Starter/Source/BayLab/Sim 下的 Layout.h、Raster.h、Scene.h | 路线曲率、采样和投影由函数给出，字形以数字行手工定义。Reference 同名文件逐字节相同。 |
| 赛车、HUD 和计时 | Reference/Source/BayLight/Sim 下的 Circuit.h、Session.h、Display.h | 用冻结控制序列重算车辆状态和结算，不从截图或外部素材恢复车辆。 |
| 关卡与参数 | 两工程的 BayLab.cpp、BayLight.cpp 与对应的头文件 | 各自的 Make 命令建立世界、出生点和 Course。Survey、Breakwater、TimingLab 以及两份 Course 均可在没有 Content 的新副本中重建。 |
| 合成输入和日志 | Tests/Record.cpp、Inputs.inl、Tests/Check.cpp 及 UE 组件 | 使用按键值与帧数生成状态，Trial.csv 源于观察者逐步选择的控制。没有真实玩家档案。 |
| 画面 | Tests/Survey.cpp、Tests/Frames.cpp、Tests/SourceFrames.cpp | 对照 [28 张图的像素摘要](Evidence/Artwork.csv)。游戏视口的 18 张画面可用本项目独立绘制器重现。 |
| 文档、评分表和制作记录 | Task、Playtest、Tests、Design.md | AI 辅助编写。规则、说明与试驾观测分别记录。 |

## 验证画面

在解压根目录的 Windows PowerShell 7 中执行下列命令。需要本题列出的 MSVC 工具链，无需启动 UE。

```powershell
pwsh -NoProfile -File Tests/VerifyArt.ps1
```

程序先执行独立 C++ 验收。10 张预览由独立程序重画，另外 18 张由 C++ 读取本题规则、预设按键或分步试驾的操作列重画。重画程序不读待检 PNG。最后单独解码 PNG，逐行比较 960×540、每像素四字节的 BGRA 数据摘要。新结果在 Local/Artwork.csv。原图和复算的像素摘要一致可验证画面的技术来源，不能单独证明著作权归属。

## 文件清单

[SOURCES.csv](SOURCES.csv) 每行对应一个交付文件，含来源、制作过程、AI 辅助方式和用途。除清单自身和 SHA256SUMS.txt 外均附 SHA256。SHA256SUMS.txt 另行覆盖清单自身。许可文本见 [RIGHTS.md](RIGHTS.md)。

- `input` 为建议的数据输入。包含开发任务、项目源文件、评测材料、作品图像和合成轨迹。用于盲测时，只向答题者提供题目、起始工程和必要环境说明，参考答案、轨迹和评分依据留给评测端。
- `rebuild` 为项目专用的 UE 序列化文件。随工程保留供执行和复测，默认采用制作它们的代码和参数表达内容。
- `audit` 为验证输出、来源清单或许可说明，供审查归档。

从根目录执行 `python -B Tests/CheckSources.py` 可离线核验完整性、图像清单和文件归类。附加 `--list-inputs` 后向标准输出列出建议输入的相对路径。清单是用途划分，实际许可范围以项目使用许可和适用合同为准。
