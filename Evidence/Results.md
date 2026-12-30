# 运行证据

本机环境和命令见上一级 ENVIRONMENT.md。直接查看 [引擎事件与原始日志校验值](EngineResult.log)、[独立程序输出](LocalRun.log) 和 [按键轨迹](trace.csv)。游戏逻辑以每秒 120 步运行。下列结果按测试层级分开。

## Windows 原生 UE 运行

| 步骤 | 实际观察 | 判定 |
|---|---|---|
| Starter Build / Maps / Batch | BayLabEditor 链接成功，Survey 与 Course 生成并加载，浏览测试返回 pass=1 | 通过 |
| Reference Build / Maps / Batch | BayLightEditor 链接成功，Breakwater、TimingLab 和 Course 就绪。[TimingLab 输入样本](UE/Race.csv) 六组均符合各自预期 | 通过 |
| Automation | BayLight.Rules 与 BayLight.Tapes 均 Success，failed=0 | 通过 |
| Pilot | Starter 按键移动、切天气并复位。Reference 经 Breakwater 的 PlayerController 发出六组按键，[实测](UE/Pilot.csv) 与独立轨迹 5515 个采样一致 | 通过 |
| Live | DX11 离屏运行游戏，Starter 取 3 帧，Reference 取 8 帧。通关与中断两组[实际轨迹](UE/Live.csv) 合计 2845 个采样一致 | 通过 |
| Trial | 按视口实际反馈分步驾驶，[临场按键与车辆观测](UE/Trial.csv) 另列 | 通过 |
| Play | 操作系统焦点、真实键盘、显示器刷新、主观难度及人工得分 | 未实测 |

### 视口截图

- Starter 的[黄昏浏览](UE/Survey16.png)、[切换天气](UE/Survey54.png)和[复位](UE/Survey70.png)。
- 参考工程的[说明](UE/Brief.png)、[过门前](UE/Gate.png)、[转场](UE/Transfer.png)、[雨夜](UE/Rain.png)和[结算](UE/Victory.png)。
- 故障与恢复的[逆向](UE/Reverse.png)、[暂停](UE/Pause.png)和[重开](UE/Reset.png)。

## 独立 C++ 测试与引擎玩法

| 情形 | 实际值 | 判定 |
|---|---|---|
| Starter | 天气、横移、复位、环绕、像素覆盖标志均为 1 | 通过 |
| 独立规则 | 39 个边界断言与 6 组冻结输入，checks=45 failed=0 | 通过 |
| Victory | 黄昏 6413 步，雨夜 6983 步，灯各 3，奖励 3 s，总计 111.63 s | 通过 |
| TimeOnly | 6410 步，第一门偏移约 3.64 m，2 灯。LIGHTS MISSING，首圈保存值为 0 | 通过 |
| LightsOnly | 8623 步，3 灯。OVER PAR，首圈保存值为 0 | 通过 |
| Interrupt | 起步倒车失败后重试。首门后暂停 240 步，恢复后过第二门，再清零。最后黄昏 120 步且 0 灯 | 通过 |
| Miss / Crash | 分别在漏门与撞栏时失败，已过门均为 0。C05 同时覆盖乱序、逆向、跨段与护栏 | 通过 |
| 输入复现 | Record.cmd 重新生成后 fc.exe /b 逐字节相同 | 通过 |
| 离线绘制和合成时钟 | 参考程序 9 帧未绘制像素数均为 0。24、30、60、90、144 FPS 合成时钟均完成两圈 | 通过 |

[仅时间达标](TimeOnly.png)和[仅灯数达标](LightsOnly.png)为独立 C++ 帧，带 REPLAY 标记。UE 中两条路线的验证见 Pilot.csv。固定步进不用于推断实机刷新率。原始引擎日志包含本机信息，随包仅保留游戏字段、测试名和校验值。

## 图形复算

独立执行 Tests/VerifyArt.ps1，10 张离线图和 18 张游戏视口图的 BGRA 像素摘要均与源码重画结果一致。详见 [像素复核表](Artwork.csv)。本版补充材料说明和核验工具，Starter、Reference 运行文件与已实测版本逐字节一致。
