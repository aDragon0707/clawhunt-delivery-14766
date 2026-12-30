# 可执行验收

在交付根目录运行 ` .\Tests\RunLocal.cmd `。任意编译、断言、轨迹写入或画面检查失败时脚本返回非零，最后应见 ALL LOCAL TESTS PASSED。

| 文件 | 验证对象 | 输出 |
|---|---|---|
| Survey.cpp | 只包含 Starter 头文件。天气、移动、重置、循环与像素覆盖 | Local/Frames/Survey.bmp |
| Check.cpp | 39 项规则及 6 组纯按键回放，含固定终态断言 | checks=45 failed=0 及 Local/trace.csv |
| Frames.cpp | 独立的边沿锁存、场景绘制、全帧覆盖、五档时钟通关 | Local/Frames/*.bmp 和 errors=0 |
| Drive.cpp | Win32 交互练习窗口，与 Reference 共用 Session 和 Paint | Local/Drive.exe，需单独启动 |
| Record.cpp | 离线控制器，只产生候选按键序列 | Local/Candidate.inl |

### 回放语义

冻结文件位于 Reference/Source/BayLight/Sim/Inputs.inl。每条事件写入从 0 起算的模拟帧和按键掩码，持续到下一次变更。末条仅为停止哨兵。帧时间为 frame / 120 s。W、S、A、D 为 1、2、4、8，Enter、P、R 为 16、32、64。后面三个按键只在按下瞬间保持一个模拟步。按键列表不含里程、速度或成绩。检查程序直接读取冻结数组，不调用录制控制器。

trace.csv 在按键变化、每秒、过门、模式切换和终止时记录执行后的状态。ticks 是本圈计时步，hold 不累加。s1 至 s4 是分段步数，bank 为首圈保存步数，bonus 为雨夜赠秒。速度单位 m/s，距离单位 m，traction 是转向需求受限比例。HUD 的 GRIP 还计入天气和地面系数。最后一帧的序号比总帧数少 1。

| 输入组 | 操作与预期 | 标准结果 |
|---|---|---|
| Victory | 两圈稳定过门，第一圈后确认继续 | CLEAR，6413 + 6983 步，3 + 3 灯，奖励 3 s |
| TimeOnly | 第一门在路面内、点灯区外穿越 | LIGHTS MISSING，6410 步，2 灯，无晋级 |
| LightsOnly | 降低巡航速度但每门仍满足点灯速度 | OVER PAR，8623 步，3 灯，无晋级 |
| Interrupt | 起步倒车失败、重试、第一门后暂停 240 步、恢复、第二门后重开 | RUN，重开后 120 步，灯和分段清空 |
| Miss | 第一门从路肩穿过 | MISSED GATE，0 门 |
| Crash | 油门到底，起步后不转向 | HIT BARRIER，0 门 |

### 可复核录制

```powershell
.\Tests\Record.cmd
fc.exe /b Local\Candidate.inl Reference\Source\BayLight\Sim\Inputs.inl
```

录制器使用赛道曲率、偏移和车速决定每次按键。只写 Local/Candidate.inl，不会覆盖验收输入。若比较不一致，应先定位工具链、浮点模式和规则差异，保留旧基准。

### UE 入口

执行 ENVIRONMENT.md 中的 Build、Maps、Batch 和 Automation。BayLight.Rules 使用同份 Cases.h，BayLight.Tapes 逐个比较回放终态。TimingLab 的 Batch 独立检查真实加载的数据资产、地图和组件。判定有三层证据，分别是独立 C++、UE 无窗口、窗口输入与显示。任何一层缺失都要单列。

### 控制器试玩复核

`Pilot` 从初始画面进入正式关卡，逐步触发时间达标、灯数达标、漏门、撞栏、通关和中断重试。按键由 UE 的 InputKey 事件送入控制器，游戏组件仍从 IsInputKeyDown 与 WasInputKeyJustPressed 读取，不调用示范功能。引擎每个逻辑帧对应一个模拟步。两次试验之间留出空帧释放按键。真实运行需要核对日志中 BAY_BEGIN、BAY_KEY、BAY_DRIVE_END 和 BAY_DRIVE_DONE。

`Live` 使用同一控制器，保留完整通关和中断重试两组路线，渲染真实游戏视口。截取入门、检查门、第一阶段通过、雨夜、通关、逆向失败、暂停及复位八种状态。窗口试玩仍可使用 Play。两个环节都不能代替真人对手感和系统键盘焦点的观察。

在两组运行后，从交付根目录执行下面的校验。脚本只依赖 Python 标准库，按输入编号和模拟帧对齐独立轨迹，逐项检查按键、用时、里程、速度、偏移、门序、灯数、四段计时、首圈成绩、奖励和失败原因，缺行或错误值都会失败。勿用 Python 的 -O 参数运行。

```powershell
python -B Tests\VerifyInput.py Pilot
python -B Tests\VerifyInput.py Live
```

## 观察后分步驾驶

可用这一方式在正式关卡自行尝试路线，记录自己选择的控制序列。先完成 Build、Maps。在 Windows PowerShell 7 的第一个终端从解压根目录运行 `.\Reference\Run.ps1 Trial`。只在开发版本显式开启。等待 `Reference/Saved/BayQA/Trial-*/Step000.png` 出现，再从同一根目录的第二个终端按需发送一条操作。每次先查看输出路径给出的 UE 截图，决定下一步。

```powershell
python -B Tests\Steer.py ENTER
python -B Tests\Steer.py W 180
python -B Tests\Steer.py WD 18
python -B Tests\Steer.py NONE 24
python -B Tests\Steer.py P
python -B Tests\Steer.py WD 240
python -B Tests\Steer.py P
python -B Tests\Steer.py R
python -B Tests\Steer.py QUIT
```

每步 1 至 1200 帧，120 帧对应 1 秒模拟时间。W、S、A、D 可组合。NONE 表示松开，ENTER、P、R 仅第一帧触发边沿。命令间观察画面时模拟冻结。测试 P 暂停时仍需显式输入驾驶帧并比较前后状态。各步仅传整数按键掩码与帧数，游戏经 PlayerController 采样，不接受坐标或成绩。每步在独立的 Trial 目录留下按键文本和截图。Trial.log 的 BAY_TRIAL 记录帧数与结果。完成后用 QUIT 关闭，空闲 150 秒会自动以未完成退出。每次最多 255 步，单个工程一次只开一个试驾进程。此模式与自由驾驶的 Play 分开取证。

## 来源和画面

- `python -B Tests/CheckSources.py` 逐项核对 SOURCES.csv、SHA256SUMS.txt、素材与图像摘要。加 `--list-inputs` 可输出仅供数据导入的建议路径。请按实际许可范围使用。
- `pwsh -NoProfile -File Tests/VerifyArt.ps1` 可从命令行复验画面。先运行原有 RunLocal，再分别用两个工程的头文件编译 SourceFrames.cpp。此程序只取按键、帧数和项目设定。在第二步解码并比对交付图像，全程不启动编辑器。
- 验收时检查退出码、Local/Artwork.csv 和 28/28 结论。图像文件重编码可能改变文件摘要。像素摘要所用格式为 960×540、左上角起逐行、每像素 B、G、R、A 各 8 位。
