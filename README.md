# Immersive SSA

参考 RTW Surround/Immersive Sound Analyzer 的**沉浸声空间分析插件**：把多声道（5.1 / 7.1 / 5.1.4 / 7.1.4）音频实时映射成一张俯视声场图，一眼看出声像重心、幻像声源、声道电平分布与相位关系。

- 目标宿主格式：VST3 / AU / Standalone（AAX 待接入，见说明书第 10 节）
- 核心算法与 GUI 完全解耦，`ssa_dsp` 是零外部依赖的纯 C++17 静态库
- 3D 球面显示**不在本仓库实现**，后续直接复用 Luminous 的成果

## 当前状态

| 模块 | 状态 |
|------|------|
| `dsp/core` FFT / 滤波器 / 数学工具 | ✅ |
| `dsp/router` 通道配置 + JSON 解析 + 路由 | ✅ |
| `dsp/loudness` BS.1770-5（M/S/I、TruePeak、加权） | ✅ 算法完成，未接 UI |
| `dsp/ssa` 2D 声场分析（向量 / PSI / DMI / 相位相关） | ✅ |
| `dsp/meter` 电平表引擎（8 种刻度） | ✅ 未接 UI |
| `dsp/view` 空间映射（三种呈现形态） | ✅ |
| `plugin` JUCE VST3 + Standalone | ✅ 可编译、可加载（含内置说明书） |
| APVTS 参数 / 状态持久化 | ⬜ TODO |
| EBU Tech 3341 测试矢量验收 | ⬜ TODO |
| macOS AU | ✅ CI 已验证（通用二元编译 + 171 断言 + `auval` 通过），未在真机 DAW 实测 |
| macOS AAX（Pro Tools 唯一入口） | ⬜ TODO（需 Avid 开发者账号 + AAX SDK + PACE 签名） |

单元测试：`ssa_tests` 共 171 项断言全绿（core / router / loudness / ssa / meter / layout）。

用户说明书：[`docs/ISA_User_Manual_zh.md`](./docs/ISA_User_Manual_zh.md) —— 四组读数的含义与计算式、三形态/三相关性、校准电平、声道映射、已知限制、macOS / Pro Tools 格式评估。插件面板 ISA 标识下方的 `?` 按钮可在应用内直接打开同一份内容。

## 三种呈现形态

同一时刻只显示**一个空间**，中层（Bed）与上层（Height）叠加在同一空间里，用颜色区分：中层青色、上层橙色。

1. **方角房**（默认）——矩形房间 + 四角扬声器，"房子"轮廓，复刻 RTW 5.1.4 观感；上层按 45° 仰角内缩投影到房间内。
2. **极坐标**——圆形空间，带淡淡年轮状参考圆（半径线性对应 −60…0 dBFS），用来目测实际轮廓与标准圆的偏差。
3. **多边形房**——房间形状随声道数变化：5.1 为四边形 + 屋顶，7.1 为正六边形 + 屋顶；C 声道即屋顶顶点，各声道电平等高时顶点落在与其他声道同一圆周上，不会虚高。

## 目录结构

```
src/
  dsp/            # DSP 核心（不依赖 JUCE）
    core/ router/ loudness/ ssa/ meter/ view/ common/
  plugin/         # JUCE 封装（VST3 / Standalone）
  tests/          # 单元测试（自建极简 harness）
docs/             # 架构、验证路线、GUI 策略、模块开发日志
FieldTest/        # Reaper 现场测试工程（音频素材不入库）
third_party/JUCE  # 依赖，不入库
```

## 构建

依赖：Visual Studio 2022/2026（MSVC x64）+ CMake。JUCE 不在仓库里，先拉一份：

```powershell
git clone --depth 1 --branch 8.0.12 https://github.com/juce-framework/JUCE third_party/JUCE
```

> **注意 CMake 版本**：构建目录由 VS 自带的 CMake（4.3.x）生成，若 PATH 上是另一套 CMake（如 4.4.x），重新配置会因模块混用报 `No preprocessor test for "PellesC"`。编译时请固定使用 VS 自带的那一份：

```powershell
$cm = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

# 单元测试
& $cm -S src -B src/build
& $cm --build src/build --target ssa_tests --config Debug
& src\build\tests\Debug\ssa_tests.exe

# VST3（构建后自动安装到公共 VST3 目录）
& $cm --build src/build --target ImmersiveSSA_VST3 --config Debug

# 独立版，不用宿主即可看界面
& $cm --build src/build --target ImmersiveSSA_Standalone --config Debug
```

macOS（VST3 + AU + Standalone，arm64 + x86_64 通用包）：见 [`docs/ISA_macOS_Build_Guide.md`](./docs/ISA_macOS_Build_Guide.md)，一条命令即 `./scripts/build-macos.sh`；也可用 GitHub Actions 的 `macos-build` 工作流出 unsigned 三件套。

## 文档

全部在 [`docs/`](./docs/README.md)，入口是 [docs/README.md](./docs/README.md)：

- `ISA_User_Manual_zh.md` — 用户说明书（读数公式、三形态、校准电平、格式评估）
- `ISA_macOS_Build_Guide.md` — macOS 构建、auval、签名与公证、CI 出包
- `Immersive_SSA_architecture_Design.md` — 架构与模块清单（现行 v1.1）
- `Immersive_SSA_GUI_Visual_Strategy_v2.0.md` — 三种空间形态的视觉规范
- `Immersive_SSA_Verification.md` — 已验/待验清单与验收标准
- `Immersive_SSA_Compile_Environment_Deploy_Guide_v1.0.md` — 编译环境（含 CMake 版本坑）

## 路线图

- **P1** DSP 内核 + 三种形态可视化（已完成）
- **P2** 参数化：格式切换、视图切换、叠加显示开关进 APVTS 并持久化
- **P3** 电平表与响度读数上屏（LUFS-I/S/M、TruePeak、8 种表头）
- **P4** 标准验收：EBU Tech 3341 矢量、与 libebur128 交叉比对
- **P5** 3D 显示交给 Luminous；本仓库只保留接口
- **P6** macOS AU / AAX、鸿蒙端（AU 构建配置已完成，待真机验证；AAX 待 PACE）
