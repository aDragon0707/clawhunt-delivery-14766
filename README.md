# 海湾灯塔 / Bay Light

**Windows x64 · Unreal Engine 5.6.1 · 困难级单人计时赛**

![黄昏进入第一座航标门，UE 视口](Evidence/UE/Gate.png)

沿堤岸正向跑完两圈。每圈穿过三道薄荷绿标线，过门时至少 65 km/h，并在时限内通过终点。黄昏限时 66 秒，60 秒内含压线完成可为雨夜争取额外 3 秒。第二圈的点灯区更窄，转向抓地更低。两圈全部成功才能结算。

## 从哪里开始

| 用途 | 入口 |
|---|---|
| 读题或独立发题 | [原始需求和开发题](Task/Original.md) · [独立起始工程](Starter/README.md) · [版本与环境](ENVIRONMENT.md) |
| 运行成品 | [参考工程](Reference/README.md) · [逐项对照](Task/Traceability.md) |
| 复测 | [可执行测试和按键回放](Tests/README.md) · [实测记录](Evidence/Results.md) · [引擎结果](Evidence/EngineResult.log) |
| 观察手感 | [试玩方案](Playtest/Guide.md) · [100 分评分表](Playtest/Scores.csv) · [分步试驾反馈](Playtest/Observed.md) |
| 复核来源 | [制作和改版记录](Design.md) · [来源复核](PROVENANCE.md) · [逐文件清单](SOURCES.csv) · [项目许可](RIGHTS.md) · [依赖](DEPENDENCIES.md) |

## 启动游戏

解压到新的纯英文短路径。需要本机具备所列引擎及 C++ 工具链，本包提供源码与已生成关卡。打开 PowerShell 7，在解压根目录执行下列命令。替换引擎路径。首次编译和着色器准备可能较久。

```powershell
$UE = 'F:\Epic\UE_5.6'
.\Reference\Run.ps1 Build -UE $UE
.\Reference\Run.ps1 Maps -UE $UE
.\Reference\Run.ps1 Play -UE $UE
```

**Enter** 起跑、继续或重试。**W / S** 加速、减速及倒车。**A / D** 转向。**P** 暂停恢复。**R** 清零重开。**T** 观看示范。**Esc** 退出。开局先短按右转，观察下方 OFFSET 和右上方门距，接近目标前让车身回到中线。

## 检查结果

独立规则与回放入口为 `.\Tests\RunLocal.cmd`。引擎复测请按 [运行顺序](ENVIRONMENT.md) 从 Starter 开始，再打开 Reference。随包的 [状态抽样](Evidence/trace.csv)、[真实按键观测](Evidence/UE/Pilot.csv)、[通关](Evidence/UE/Victory.png)、[暂停](Evidence/UE/Pause.png) 可直接互查。Starter 不引用答案工程，单独发题只需 Starter、Task/Original.md 和环境说明。

![雨夜开始，UE 视口](Evidence/UE/Rain.png)

## 作品来源

赛道、赛车、灯塔和字形由项目源码绘制。在 PowerShell 7 执行 `.\Tests\VerifyArt.ps1` 可从独立 C++ 重画并核对全部 28 张图。运行 `python -B Tests/CheckSources.py` 核对文件摘要与来源。输入筛选、二进制资产重建及使用范围见 [来源说明](PROVENANCE.md) 和 [使用许可](RIGHTS.md)。

UE 运行记录包含控制器按键回放、逐步选择按键的试驾及离屏视口截图。真实键盘焦点和主观评分由独立试玩者记录。
