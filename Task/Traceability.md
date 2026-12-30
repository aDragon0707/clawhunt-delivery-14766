# 需求与证据索引

具体键位与阈值见 Original.md。P 编号对应 Playtest/Guide.md。C 编号对应 Reference/Source/BayLight/Sim/Cases.h，回放名对应 Inputs.inl。下表为判定标准，实际状态见 Evidence/Results.md。

| 编号 | 实现 | 触发与通过条件 | 复核 |
|---|---|---|---|
| B01 | BayLab、BayLight 各自的 Run.ps1 和 MakeCommandlet | 从两份空生成目录分别 Build、Maps、Batch、Play。Survey 可浏览，Breakwater 可起跑。 | Survey.cpp、P1 |
| B02 | Circuit.h 的 Car、Display.h | 同速左右转、松手、刹车、雨天和路肩。转向有方向和回正，低抓地改变响应。 | C02、C03、P2 |
| B03 | Layout.h、Race::sweep、Lap | 从第一门正向开到终点。门序 1 至 4，段和等于圈时，边界包含 ±6 m。 | C01、C05.edge、C07.split、unevenSplits、Victory、P3 |
| B04 | Race::credit、sweep | 倒车、跳段、跳门、撞护栏，均不能记作有效圈。 | C05、Miss、Crash、P4 |
| B05 | Race::credit | 仅时间、仅三灯、两者均无皆失败。都满足才允许转场，雨夜重新检查。 | C06、C07.wetAccuracy、TimeOnly、LightsOnly、P5 |
| B06 | Course、Race::deadline | 60 s 与多一步的黄昏成绩分别得到 3 和 0 秒奖励。雨夜按累计限时结算。 | C07.duskDeadline、transfer、wetDeadline、Victory、P6、P8 |
| B07 | Race::step、Session、Display | 起步倒车失败重试、暂停恢复、越线和雨夜重开，均无残余计时或灯数。 | C04、C08、Interrupt、P7 |
| B08 | Tests、TimingLab、BayLight.Rules 和 BayLight.Tapes | 核对冻结输入、逐项断言、UE 报告、窗口与人工操作记录。 | Tests/README.md、P9 |
| B09 | ENVIRONMENT、SOURCES、RIGHTS | 两份项目可分别重建。文件均有来源记录，28 张图可重画，许可说明训练、评测、改写用途和上游边界。 | CheckSources.py、VerifyArt.ps1、RIGHTS.md |
