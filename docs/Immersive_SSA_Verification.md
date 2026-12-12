# Immersive SSA 验证与验收

> **版本**: v1.3  
> **日期**: 2026-12-12  
> **说明**: 本文档 v1.0 是"计划怎么验"，v1.1 改为"已经验了什么、还差什么"。v1.2 补入说明书与四组读数的口径核对；v1.3 补入 macOS（VST3/AU）构建配置状态。未完成项明确标 ⬜，不写成已完成。

---

## 一、验证策略与当前落点

```
①离线算法验证 ──▶ ②标准矢量比对 ──▶ ③实时性能 ──▶ ④宿主实测
     ✅ 已做            ⬜ 未做          ⬜ 未做        🔶 部分（能加载，未长跑）
```

- **①离线**：纯 DSP 单测，不碰音频 IO。现在是主力手段。
- **②标准矢量**：EBU Tech 3341/3342 官方 wav 比对数，未做。
- **③实时**：48 kHz / 16ch 连续跑，未做量化。
- **④宿主**：VST3 已能在公共目录被扫描到，实际在 Reaper 里加载、播 5.1.4 素材这一步还没做记录。

---

## 二、已通过的自动化验证

命令（VS 自带 CMake）：

```powershell
& $cm --build src/build --target ssa_tests --config Debug
& src\build\tests\Debug\ssa_tests.exe
```

最近一次结果：**171 项断言通过，0 失败**。测试是自己写的极简 harness（`test_main.cpp` 里的 `CHECK` / `CHECK_NEAR` 宏 + `run_xxx_tests()` 聚合），不依赖 gtest。

| 测试文件 | 覆盖内容 | 说明 |
|----------|----------|------|
| `test_core_dsp.cpp` | 数学换算、FFT 正逆变换往返、冲激响应、高通滤波 | 频域正确性的地基 |
| `test_router.cpp` | JSON 配置解析、5.1 路由、5.1.4 路由 | 含按 ID 匹配的用例 |
| `test_loudness.cpp` | 静音、单声道满刻度、TruePeak | 数值与 BS.1770 理论值对齐 |
| `test_ssa.cpp` | 5 个场景：仅 L、L=R 同相、L=R 反相、L 强 R 弱、仅 Tfr | 附带 ASCII 声场图，肉眼可读 PSI/DMI/相位是否合理 |
| `test_meter.cpp` | 8 种预设生成、SamplePeak 精度、引擎换刻度与 reset | 原先写了但**没挂进 `runAllTests()`**，2026-12 修好后才真正执行 |
| `test_layout.cpp` | 顶点角、5.1.4 方角房、7.1.4 方角房 90° 声道 1/√2 缩短、7.1 六边形、极坐标真方位角、电平与内缩缩放、5.1 无上层、静音收拢、边相关系数映射 | 断言了"满刻度落在 0 dBFS 正方形上"与"C 电平与其他一致时顶点同高"两条设计约束 |

关键数值断言（可作为回归基线）：

| 项 | 期望 | 容差 |
|----|------|------|
| SamplePeak 满刻度输入 | 0.0 dB | ±0.1 |
| SamplePeak 0.5 输入 | −6.02 dB | ±0.1 |
| RMS 0.5 输入（1 s 窗填满） | −6.02 dB | ±0.5 |
| 静音读数 | −144.0 dB | ±0.1 |
| 顶点角度（4 声道） | 45 / 135 / 225 / 315° | ±0.5° |
| 顶点角度（6 声道） | 30 / 90 / 150 / 210 / 270 / 330° | ±0.5° |
| 方角房 45° 声道满刻度 | 半径 √2（落在方形角点） | ±0.002 |
| 方角房 90° 声道满刻度 | 半径 1.0（边中点，短 1/√2） | ±0.002 |
| 等电平时各顶点所在电平轮廓 | 切比雪夫距离 = 该电平（方角房）/ 半径 = 该电平（其余形态） | ±0.001 |

---

## 三、构建与加载验证

| 项 | 结果 |
|----|------|
| `ssa_dsp` 静态库（Core/ Router / Loudness / SSA / Meter / View） | ✅ 编译通过，仅剩 6 条"未引用参数 blockSize"警告 |
| `ImmersiveSSA_VST3`（Debug） | ✅ 编译通过并安装到 `C:\Program Files\Common Files\VST3\ImmersiveSSA.vst3` |
| `ImmersiveSSA_Standalone`（Debug） | ✅ 编译通过，启动后常驻不崩溃 |
| 内置说明书（`HelpPanel`） | ✅ 面板 ISA 标识下方的"?"按钮可打开全窗滚动说明书，Esc / × / 点遮罩关闭；中文正常、可滚动（截图 `docs/shots/2026-12-12-manual.png`） |
| macOS 构建（VST3 / AU / Standalone） | ✅ **CI 已跑通**（run `48955153863`，`macos-latest` / AppleClang 21 / CMake 4.5.1）：配置 → 通用二元构建 → 171 断言 → **`auval` 报 AU VALIDATION SUCCEEDED（严格门禁）** → 打包上传工件。🔶 未在真机 DAW 里加载过（7.1.4 识别、字体观感待人工） |
| 界面视觉验收 | 部分完成：2026-12-12 已用窗口截图确认按键面板（六个档位为刻线图形、面板宽度=方角房跨度且居中于房间）、方角房双水印、三种空间形态下的"独立"相关性表头（分别贴内墙 / 参考圆 / 参考多边形，纵向表头 +1 上 −1 下）、"?"按钮位置；**有信号时的三形态、三相关性模式、7.1.4 上层叠加仍需人工在 Reaper 里确认** |

---

## 三之二、四组读数的口径（已与 `SSA2DEngineBase.cpp` 逐行核对）

| 读数 | 实现 | 口径结论 |
|------|------|----------|
| 中层 SPL / 上层 SPL | `totalPower = Σ blockSumSquares[ch]`，`total = dbFromLinear(sqrt(totalPower / N))`，静音置 -144 | 该层**各声道块内均方之和**，即 `10·log10(Σ mean(x_i²))`；含 LFE、无 BS.2051 加权、无 K 加权，参考 0 dBFS RMS=1.0 |
| DMI | `Sx=Σ rms·sinθ`、`Sy=Σ rms·cosθ`、`M=max(rms)`，`clamp(S/M)` | 以最响声道归一化的能量重心方向；多声道齐响会被 ±1 钳制，只能读方向 |
| PSI | 逐配对 `p=(rR-rL)/(rL+rR)`、`w=1-|p|`，再取算术平均 | 只衡量左右一维；静音对（和 ≤1e-12）跳过；不含前后/高度 |
| 相关系数 | `Σxy / sqrt(Σx²Σy²)`，任一侧 <1e-18 置 0 | 零延迟、宽带、块内单值；配对集合 = phantomPairs ∪ adjacentPairs |

已修的口径缺陷：`SpatialData2D::totalSPL` 原默认 `0.0f`，当总线里没有上层（如 5.1）时上层 SPL 会误显示 `0.0 dB`；现默认 `-144.0f`，`totalLoudness` 同步改为 `-144.0f`（显示 `-inf`）。

---

## 四、未完成项（按优先级）

0. **macOS 真机 DAW 实测**：CI 已证明能编、能过 `auval`；还差在 Mac 上把 `.component` / `.vst3` 装进 Logic 与 Reaper，确认 7.1.4 被识别、中文面板与 PingFang SC 的字宽观感、12 声道总线的电平读数与 Windows 一致。

1. **EBU Tech 3341 响度矢量**：Integrated 误差应 ≤ ±0.1 LU；`seq-3341-*.wav` 全组通过；`seq-3342-*.wav` 验 Momentary 门限行为。当前 LoudnessEngine 未接 UI，也未跑矢量，属最大空白。
2. **TruePeak 过采样精度**：现在用 3 次插值近似 4× 过采样，需与 `seq-3341-6.wav` 比，误差目标 ≤ ±0.1 dB；若不过，改真 4× 多相插值。
3. **多通道加权**：BS.2051 System B/H/D/J 的声道加权系数需逐系统核对（`LoudnessEngine::configureWeights` 现在是按配置来的，缺各系统的官方系数表对照）。
4. **实时性能**：48 kHz / 16ch，单块 1024 点处理 < 1 ms、CPU < 5%、10 分钟无丢块；当前 UI 每 1/30 秒重排 `SpatialData2D`（含 vector/map 拷贝），高声道数下值得实测。
5. **宿主长跑**：Reaper 加载 VST3 → 播 5.1.4 素材 → 30 分钟观察内存曲线；`FieldTest/5.1test.rpp` 已备好测试工程（素材不入库）。
6. **与参考实现交叉**：libebur128、YouLean、iZotope Insight 三路读数比对。

---

## 五、验收标准（沿用，未变）

| 检查点 | 交付物 | 通过标准 | 状态 |
|--------|--------|----------|------|
| CP1 | DSP 单测 | 全部模块有测试且通过 | ✅ |
| CP2 | 响度算法报告 | EBU 3341 全组通过，误差 ≤ ±0.1 LU | ⬜ |
| CP3 | 实时 CLI / Standalone | 48 kHz/16ch 连续 10 分钟无丢块 | ⬜ |
| CP4 | VST3 插件 | Reaper 加载，读数与离线一致 | 🔶 能加载，读数比对未做 |
| CP5 | 视觉验收 | 三形态在 5.1.4 / 7.1.4 素材下可读、无误导 | ⬜ |

---

## 六、零成本验证工具链

| 类别 | 工具 | 许可 |
|------|------|------|
| 响度参考实现 | [libebur128](https://github.com/jiixyj/libebur128) | MIT |
| 官方测试矢量 | EBU Tech 3341 / 3342 wav | 免费下载 |
| 命令行对照 | ffmpeg `loudnorm` | LGPL/GPL |
| 商业表头对照 | YouLean Loudness Meter（免费版） | 免费 |
| 空间参考插件 | [IEM Plug-in Suite](https://plugins.iem.at/) | GPL v3 |
| 宿主 | Reaper（60 天试用不强制） | 试用 |
| 虚拟声卡 | VB-Cable（Win）/ BlackHole（macOS） | 免费 |

---

## 七、已知风险

| 风险 | 影响 | 应对 |
|------|------|------|
| EBU 矢量不过 | 响度读数不可信，专业用户不接受 | 逐帧对比 libebur128，先定位是 K 加权还是门限实现 |
| TruePeak 近似精度不足 | 母带场景误判 | 换 4× 多相 FIR |
| UI 每帧拷贝 `SpatialData2D` | 16ch 下可能掉帧 | 改成双缓冲/原子快照 |
| 测试 harness 太简陋 | 无 fixture、无 mock，重构成本高 | 需要时迁移到 Catch2 / gtest（当前不紧急） |
