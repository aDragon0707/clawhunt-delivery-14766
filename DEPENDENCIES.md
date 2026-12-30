# 外部依赖和使用条件

本包提供项目作品及本题测试。引擎和开发工具均由运行方另行取得。下列厂商文档仅供查询，程序无需访问这些网页。实际适用版本由使用者的安装、服务和有效合同确定。

| 依赖或服务 | 在本题中的作用 | 交付边界 |
|---|---|---|
| Epic Games Unreal Engine 5.6.1 及自带 UBT、.NET | 编译项目模块、生成关卡、执行测试与游戏 | 工程仅调用引擎接口。无引擎源码、程序、插件、示例或默认素材。接收方自行取得引擎使用许可。 |
| Microsoft Visual Studio 2022 Build Tools、MSVC、Windows SDK、.NET Framework SDK | C++ 构建、链接和 Windows 图像读出 | 只分发本题源码与命令。无安装程序、运行库、头文件或 SDK 库副本。实际复测使用 4.6.2 Framework SDK。 |
| Windows、PowerShell 7、cmd.exe、System.Drawing | 启动测试、读取画面像素 | 使用本机已有组件，按本机所装产品条款使用。 |
| Python 3.12 | 可选的按键和来源复核 | 使用标准库，不捆绑解释器或第三方包。 |
| OpenAI Codex | 制作时辅助写作、编程与验证 | 包内无模型、API、服务密钥或其他客户数据，运行时无此依赖。 |

## 条款索引

- [Epic 引擎许可变更记录](https://www.unrealengine.com/eula-change-log/unreal)和 [Epic 的项目训练说明](https://www.unrealengine.com/ue-devs-can-now-choose-to-train-ai-models-on-their-projects)说明了许可变化和既有用户接受新版的条件。须依据实际适用的引擎协议。不能仅凭软件版本推定已经接受新条款。自定义许可依其约定。
- [OpenAI 使用条款](https://openai.com/policies/terms-of-use/)与[商业服务协议](https://openai.com/policies/services-agreement/)分别列出输出归属和竞争性模型开发限制，实际适用的合同决定范围与例外。[服务条款第 4 节](https://openai.com/policies/service-terms/)提示代码输出可能涉及第三方许可。项目许可限于交付方可处分的权利。
- Windows、MSVC 和 SDK 依运行方安装版本的 Microsoft 随附条款。PowerShell、Python 及相关组件按各自随附许可使用，均未复制入包。

本题没有引入需随作品再分发的外购素材、开源素材包、素材商店文件、第三方字体、配乐、音效、贴图、车模或外部代码库。这里列出的工具和服务名称用于识别兼容环境及制作过程。
