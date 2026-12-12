# 文档索引

> 最后同步：2026-12-12（与代码 `d5704e9` 之后的工作树一致：说明书 + 问号按钮）

| 文档 | 讲什么 | 状态 |
|------|--------|------|
| [ISA_User_Manual_zh.md](./ISA_User_Manual_zh.md) | **用户说明书**：四组读数的含义与计算式、三形态/三相关性、校准电平、声道映射、已知限制、macOS/Pro Tools 格式评估 | ✅ 现行 v0.9 |
| [ISA_macOS_Build_Guide.md](./ISA_macOS_Build_Guide.md) | macOS 构建（VST3/AU/Standalone 通用包）、`auval` 校验、签名与公证、GitHub Actions 出包、可移植性改动清单 | ✅ 现行 v1.0（未在真机验证） |
| [Immersive_SSA_architecture_Design.md](./Immersive_SSA_architecture_Design.md) | 架构、模块清单、数据结构、总线映射、决策记录 | ✅ 现行 v1.1 |
| [Immersive_SSA_GUI_Visual_Strategy_v2.0.md](./Immersive_SSA_GUI_Visual_Strategy_v2.0.md) | 三种空间形态的几何/配色/交互规范 | ✅ 现行 v2.0 |
| [Immersive_SSA_Verification.md](./Immersive_SSA_Verification.md) | 已验 / 待验清单、验收标准、工具链 | ✅ 现行 v1.1 |
| [Immersive_SSA_Compile_Environment_Deploy_Guide_v1.0.md](./Immersive_SSA_Compile_Environment_Deploy_Guide_v1.0.md) | 编译环境与构建命令 | ✅ 现行 v1.1（文件名沿用 v1.0） |
| [meter-dev-log.md](./meter-dev-log.md) | 电平表模块开发日志与复核记录 | ✅ 已完成，留档 |
| [Immersive_SSA_GUI_Visual_Strategy_v1.0.md](./Immersive_SSA_GUI_Visual_Strategy_v1.0.md) | 旧视觉方案 | ⚠️ 已作废，仅存 RTW 风险分析 |
| [Build_environment_depolyment_Guide.md](./Build_environment_depolyment_Guide.md) | 旧的聊天回复粘贴 | ↪️ 仅为指向正式部署指南的索引页 |

## 三句话现状

1. DSP 内核（core / router / loudness / ssa / meter / view）完成，171 项断言全绿。
2. 插件（VST3 + Standalone）可编译可加载，界面为"单空间 + 三形态页签"，中上层异色叠加；面板内含 ISA 标识与"?"说明书面板。
3. 缺口：APVTS 参数与持久化、电平表/响度读数上屏、EBU 3341 矢量验收、3D（交给 Luminous）、macOS AAX。

## 文档维护约定

- 改代码导致行为变化时，同步改对应文档，并在文首更新版本与日期。
- 结论要区分为"已验证 / 未验证 / 已作废"，不要用"应该可以"。
- 作废文档不要删，降级为存档并在文首指向替代文档——保留"当初为什么这么做"的上下文。
