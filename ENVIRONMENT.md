# 复现与验收

## 环境

本机使用 Windows x64 10.0.26300、PowerShell 7.7、Unreal Engine 5.6.1 CL 44394996、VS 2022 Build Tools 和 Windows SDK 10.0.22621.0。UnrealBuildTool 实际选择 MSVC 14.38.33145，独立 C++ 程序使用 vcvars64 默认工具链。显卡为 NVIDIA GeForce RTX 3060 Laptop GPU。以 Development Editor Win64 和 -game 运行，未制作 Shipping 安装包。

安装 UE 时保留 Windows 平台支持。项目要求 UBT 能读取 .NET Framework SDK。本机通过仅对构建进程生效的 UE_SDKS_ROOT 使用微软 .NET Framework SDK 4.6.2 的 Include/um 和 Lib/um/x64。已有系统注册 SDK 的主机可直接构建。UE 内置 .NET 8.0.300 负责启动 UBT，两者用途不同。脚本核对 Build.version，项目不加载额外商店插件。Python 3.12 可用于核对来源、独立对照键盘日志和分步驾驶，只调用标准库。

将交付包解压到新的**纯英文短路径**，例如 D:\BayLight。当前 MSVC 读入含中文绝对路径的嵌套响应文件时曾报 D8022。若迁移旧工作目录，保留原件，用新目录解压，避免沿用旧的 Intermediate 缓存。工作目录须可写，安装路径可替换。所有命令从解压根目录的 PowerShell 7 执行。

## 第一次运行

```powershell
$UE = 'F:\Epic\UE_5.6'
.\Tests\RunLocal.cmd
.\Starter\Run.ps1 Build -UE $UE
.\Starter\Run.ps1 Maps -UE $UE
.\Starter\Run.ps1 Batch -UE $UE
.\Starter\Run.ps1 Pilot -UE $UE
.\Starter\Run.ps1 Live -UE $UE
.\Starter\Run.ps1 Play -UE $UE
```

关闭 Starter 窗口后再继续。只体验游戏时可在完成 Reference 的 Build 和 Maps 后运行 Play。

```powershell
.\Reference\Run.ps1 Build -UE $UE
.\Reference\Run.ps1 Maps -UE $UE
.\Reference\Run.ps1 Batch -UE $UE
.\Reference\Run.ps1 Automation -UE $UE
.\Reference\Run.ps1 Pilot -UE $UE
python -B .\Tests\VerifyInput.py Pilot
.\Reference\Run.ps1 Live -UE $UE
python -B .\Tests\VerifyInput.py Live
.\Reference\Run.ps1 Play -UE $UE
```

| 步骤 | 作用与确认方法 |
|---|---|
| RunLocal | 串行生成独立 C++ 程序，执行 Starter 预览、规则、轨迹和帧率验证。无 vswhere 时传入 VS 安装路径，如 ` .\Tests\RunLocal.cmd "D:\VS2022\BuildTools" `。练习窗口由 ` .\Local\Drive.exe ` 单独启动。 |
| Build | 用对应 Editor 目标生成 Binaries/Win64 下的模块，最多一个编译动作。Compile 只做可选的 Game 目标 -NoLink 检查，不能替代 Build。 |
| Maps | 运行项目原生 Make 命令并确认 Content/Harbor 下的地图和数据资产。随包有已生成文件。为保护编辑，已有同名资产会跳过。验证从零制图可另建只含 Config、Source、.uproject 和 Run.ps1 的新副本，执行 Build 和 Maps。 |
| Batch | NullRHI 无窗口关卡测试。Starter 载入 Survey。Reference 在 TimingLab 加载 Course 资产，每个引擎帧最多走 60 个固定步，6 段全部满足预期才算通过。检查 Race.log 的 BAY_RESULT 和 BAY_TAPE。 |
| Automation | 仅 Reference。确认 Report-*/index.json 中 BayLight.Rules 与 BayLight.Tapes 均为 Success 且 failed 为 0。 |
| Pilot | 经游戏 PlayerController 逐帧发出按键事件。Starter 测天气、移动和复位，Reference 在 Breakwater 测 6 组输入。NullRHI，无需显卡出图。 |
| Live | 使用实际图形设备离屏运行 -game，按 120 Hz 固定步发送游戏内按键，抓取 UE 视口 PNG。Starter 采 3 帧，Reference 走通关和中断重试，采 8 帧。无需桌面键鼠操作。 |
| Trial | 仅 Reference。引擎离屏渲染，每次由观察者选择操作及帧数，核对截图和事件。操作见 Tests/README.md。 |
| Play | 以 1280×720 窗口启动，手动驾驶。此项另做焦点、真实键盘、帧率和驾驶感受评估。 |

All 只包含 Build、Maps、Batch 和适用的 Automation。Pilot、Live、Trial 和 Play 分开运行。Live 首次启动可因着色器编译而耗时，正式验收请在资源充足时逐项运行，上一项结束后再开始下一项。固定模拟时钟的结果不代表实际每秒渲染帧数。

日志在各工程 Saved/BayQA 下。构建、制图与关卡分别看 Build.log、Make.log、Race.log。按键测试看 Pilot.log 和 Live.log。报告与截图使用运行目录，复核时从干净副本开始。原始引擎日志可能包含机器信息，仅供本地核对。

## 快速来源复核

从解压根目录运行 `python -B Tests/CheckSources.py`。如需重算画面，再执行 `pwsh -NoProfile -File Tests/VerifyArt.ps1`。第二项使用 Windows 上的 PowerShell 7.2 或更高版本、System.Drawing 和 MSVC x64，包含一次 RunLocal。输出均在 Local 目录。
