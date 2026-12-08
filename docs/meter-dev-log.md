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

## TODO

- [ ] 完善 MeterConfig.h
- [ ] 新增 MeterReading.h
- [ ] 新增 IMeterScale.h
- [ ] 实现各刻度策略
- [ ] 实现 MeterEngine
- [ ] 更新 CMakeLists.txt
- [ ] 新增 test_meter.cpp
- [ ] 编译运行测试

## 实施计划（防会话丢失记录）

为降低长会话中断/卡死带来的上下文丢失，后续工作按以下小步执行，每一步完成后更新 TODO 并写回本文件。

### 文件清单

- `src/dsp/meter/MeterConfig.h` — 已存在，待补 `makePreset()` 声明/实现位置。
- `src/dsp/meter/MeterReading.h` — 新增：输出结构。
- `src/dsp/meter/IMeterScale.h` — 新增：策略接口。
- `src/dsp/meter/scales/*.h, *.cpp` — 新增：各刻度策略实现。
- `src/dsp/meter/MeterEngine.h/.cpp` — 新增：统一调度引擎。
- `src/dsp/meter/MeterConfig.cpp` — 新增：`makePreset()` 工厂实现。
- `src/dsp/CMakeLists.txt` — 更新：加入 meter 源文件。
- `src/tests/test_meter.cpp` — 新增：单元测试。
- `src/tests/CMakeLists.txt` — 更新：加入 test_meter.cpp。

### 步骤

1. 完善 `MeterConfig.h`：确认无需改动结构，仅明确 `makePreset()` 在 `MeterConfig.cpp` 中实现。
2. 新增 `MeterReading.h`：
   - `MeterReading` 结构，包含 `perChannel` vector、`maxLevelDb`、`peakHoldDb`、`clip` bool、`settled` bool。
3. 新增 `IMeterScale.h`：
   - 纯虚接口：`prepare(double sampleRate, int blockSize)`、`process(const float* data, int numSamples)`、`getReading()`、`reset()`、`getConfig()`。
4. 实现 `MeterConfig.cpp` 中的 `makePreset()`：
   - 为 `SamplePeak / TruePeak / VU / RMS / LUFSMomentary / DIN / BBC / DBFS10ms` 返回合理默认配置。
5. 实现各刻度策略（在 `src/dsp/meter/scales/` 下）：
   - `SamplePeakScale`
   - `TruePeakScale`
   - `VUScale`
   - `RMSScale`
   - `LUFSMomentaryScale`
   - `DINScale`
   - `BBCScale`
   - `DBFS10msScale`
6. 实现 `MeterEngine.h/.cpp`：
   - 持有 `std::unique_ptr<IMeterScale>`，根据 `MeterConfig.scale.type` 选择策略。
   - 支持 `prepare / process / reset / getReading / setConfig`。
7. 更新 `src/dsp/CMakeLists.txt`：
   - 把 `meter/MeterConfig.cpp`、`meter/MeterEngine.cpp`、`meter/scales/*.cpp` 加入 `ssa_dsp`。
8. 新增 `src/tests/test_meter.cpp`：
   - 测试 `makePreset()` 各预设有效。
   - 测试 `SamplePeakScale` 对已知输入返回预期 dB。
   - 测试 `MeterEngine` 策略切换和 reset。
9. 编译运行：
   - `cmake -S src -B src/build`（如未生成）
   - `cmake --build src/build --target ssa_tests`
   - `ctest --test-dir src/build --output-on-failure`

### 进度

TODO 由工具 `TodoList` 维护，本文件不再重复勾选，仅记录关键决策和异常。
