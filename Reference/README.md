# BayLight · 参考实现

请先解压至纯英文短路径。在本目录运行 ` .\Run.ps1 Build `、` .\Run.ps1 Maps `、` .\Run.ps1 Batch `、` .\Run.ps1 Automation `、` .\Run.ps1 Pilot ` 和 ` .\Run.ps1 Live `，最后以 ` .\Run.ps1 Play ` 启动交互窗口。环境和日志要求见上级 ENVIRONMENT.md。首次运行前必须完成 Build 和 Maps。按观察结果分步驾驶可用 ` .\Run.ps1 Trial ` 配合 Tests/Steer.py，详见上级 Tests/README.md。若更换引擎目录，每次传入 `-UE`。

- `BayLight.cpp` 负责 GameMode、ActorComponent、数据资产、HUD、制图命令及两个 Automation 测试。Breakwater 为游戏关卡，TimingLab 为回放验证关卡。二者复用同一世界配置和驾驶组件，直接回放由 -BayBatch 显式触发。-BayPilot 在正式地图通过 PlayerController 的 InputKey 注入键盘事件，沿正常采样路径驱动，未启用示范驾驶。-BayCapture 加入实际视口截图。
- `Sim/Layout.h` 构造闭合中心线，`Circuit.h` 做车辆运动、扫线、计时和状态迁移，`Session.h` 把输入累积成固定步。运行时不需要磁盘存档。
- `Sim/Raster.h`、`Scene.h` 和 `Display.h` 使用自制字形、透视道路、海湾、灯塔、车体和雨丝。场景随行驶里程生成，编辑器里静止的关卡只含启动所需对象，需进入游戏观看。
- `Sim/Inputs.inl` 是冻结的按键变更，`Replay.h` 根据帧号注入，`Cases.h` 为边界断言。离线录制器既不参与计分也不控制玩家车辆。
- 手动按 T 可观察一次两阶段示范，R 退出示范并重开。示范自动确认阶段，人工驾驶需按 Enter。按 P 暂停人工驾驶。失败后 Enter 重新开始，Esc 退出独立运行窗口。

## 设计取舍

车体在中心线的弧长与法向坐标中运动，速度、转向响应、入弯角和横向惯性分别计算。转向越急、车速越高，可用抓地越容易耗尽。湿地与碎石还会降低横向响应。计算跨线时，对上一帧与当前帧偏移作插值，锁定跨线位置。编号顺序和单步位移上限共同阻止跳段。

每个阶段的计时只累加有效模拟步。单帧累计上限为 250 ms，严重卡顿时模拟时间会落后于挂钟。计分取整步，分段差值相加应与本圈完全相等。每次失败允许查看当前圈数据，重试时连同首圈奖励全部清除。
