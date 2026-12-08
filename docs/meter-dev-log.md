# 电平表模块开发日志

## 2026-08-31 目标与范围确认

- 实现可配置、支持多种国际标准的电平表核心引擎。
- 本次范围：核心引擎 + 刻度策略 + 单元测试；不改动 SSA/Loudness 内部逻辑，不处理插件参数序列化。
- 采用策略模式：`IMeterScale` + 各标准刻度实现 + `MeterEngine` 统一调度。

## 关键决策

- `MeterConfig.h` 保持 UI 无关，颜色用 ARGB，范围用 dB。
- 新增 `MeterPreset` 枚举和 `makePreset()` 工厂函数，覆盖 DIN / VU / BBC / SamplePeak / TruePeak / dBFS_10ms / RMS / LUFSMomentary。
- `MeterReading` 输出 per-channel 电平、peak hold、clip 状态，以及聚合 max。
- 弹道/保持逻辑由 `BallisticsConfig` / `HoldConfig` 驱动，各刻度策略内部实现。

## TODO（已于 2026-09-02 全部完成，2026-12-08 复核）

- [x] 完善 MeterConfig.h
- [x] 新增 MeterReading.h
- [x] 新增 IMeterScale.h
- [x] 实现各刻度策略（8 种）
- [x] 实现 MeterEngine
- [x] 更新 CMakeLists.txt
- [x] 新增 test_meter.cpp
- [x] 编译运行测试

## 实施计划（防会话丢失记录）

为降低长会话中断/卡死带来的上下文丢失，后续工作按以下小步执行，每一步完成后更新 TODO 并写回本文件。

### 文件清单

- `src/dsp/meter/MeterConfig.h` — 配置结构 + `MeterPreset` 枚举声明。
- `src/dsp/meter/MeterConfig.cpp` — `makePreset()` 工厂实现。
- `src/dsp/meter/MeterReading.h` — 输出结构。
- `src/dsp/meter/IMeterScale.h` — 策略接口。
- `src/dsp/meter/scales/*.h, *.cpp` — 8 种刻度策略。
- `src/dsp/meter/MeterEngine.h/.cpp` — 统一调度引擎（每声道一个 scale 实例，聚合读数）。
- `src/tests/test_meter.cpp` — 单元测试。

---

## 2026-12-08 复核记录

### 1. 测试原先根本没跑

`test_meter.cpp` 里写好了 `run_meter_tests()`，但 `test_main.cpp` 的 `runAllTests()` 没有调用它——也就是说这套测试写完三个月，从来执行过 0 次。已接到调用链里，并且把新增的 `run_layout_tests()` 一并挂上。

### 2. 接上就暴露了一个真 bug：clip 判定阈值

| 刻度 | 修改前 | 问题 |
|------|--------|------|
| `SamplePeakScale` | `s > 1.0f` | 0 dBFS（采样值恰好 1.0）不亮灯 |
| `BBCScale` | `s > 1.0f` | 同上 |
| `DINScale` | `s > 1.0f` | 同上 |
| `TruePeakScale` | `s > 1.0f`（两处） | 同上 |
| `RMSScale` / `VUScale` / `DBFS10msScale` | `db >= 0.0f` | 正确 |

同一套库里两种判定语义，测试直接两条断言失败。已统一为 `s >= 1.0f`（即 ≥ 0 dBFS 判削顶），这是行业惯例，也让 9 个刻度口径一致。

### 3. 当前状态

- 引擎与 8 种刻度：编译通过、单测通过（预设生成、SamplePeak 精度、换刻度与 reset）。
- **仍未接入插件 UI**：`MeterEngine::process()` 要的是交织缓冲（`frame * numChannels + channel`），而 JUCE 的 `AudioBuffer` 是分平面的，中间缺一层适配；插件也还没有表头绘制。这是下一步接入时要补的。
- 未做：ballistics 的时间常数校核（attack/release 是否与 DIN 2925、BBC PPM 规范对齐）、多声道聚合口径（现在取各声道 max，未区分 L/R 与环绕的显示差异）。

### 4. 工程提示

- 编译必须用 VS 自带 CMake 4.3.x，PATH 上的 4.4.x 会因模块混用报 `No preprocessor test for "PellesC"`。
- 6 条 `C4100 blockSize 未引用` 警告是各刻度 `prepare()` 里留着但没用的参数，接入重采样/窗口长度后会用到，暂不消。
