# BayLab · 独立起始工程

将整个 Starter 复制到新的可写纯英文短目录。使用 Windows x64、UE 5.6.1、VS 2022 C++ x64 工具链、Windows 10/11 SDK、可供 UBT 识别的 .NET Framework SDK 与 PowerShell 7。以下命令在本目录运行。若引擎位置不同，给每条命令增加 `-UE 'D:\Epic\UE_5.6'`。

```powershell
.\Run.ps1 Build
.\Run.ps1 Maps
.\Run.ps1 Batch
.\Run.ps1 Pilot
.\Run.ps1 Live
.\Run.ps1 Play
```

`Maps` 通过项目自己的 BayLabMake 命令生成 Survey 关卡与 Course 数据资产，保留同名现有文件。包内已含生成后的地图和资产。Batch 在无窗口关卡中检查天气、移动和画面缓冲。Pilot 经 PlayerController 按住 W 和 D，切换天气后按 R 复位。Live 在支持 DX11 的主机离屏渲染相同操作，在 Saved/BayQA 留下 Survey16、Survey54、Survey70 三幅 PNG。Play 进入交互浏览模式。

W/S 前后浏览，A/D 横移，Enter 切换天气，R 回到起点。当前没有计时、车辆动力学、点灯判定和通关流程。请从 `Source/BayLab/Sim/Session.h` 开始实现。绘制入口为 `Scene.h`，路线和预设为 `Layout.h`。组件逐帧传入持续按键位和单次边沿。W/S/A/D 对应 1/2/4/8，Enter/P/R/T 对应 16/32/64/128。HUD 将 960×540 画面上传到运行时纹理。

独立复测应从本目录开始，避免把本机生成物当作起始内容。
