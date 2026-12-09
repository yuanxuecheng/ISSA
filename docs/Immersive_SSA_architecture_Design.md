# Immersive SSA 架构设计（As-Built）

> **版本**: v1.1  
> **日期**: 2026-12-08  
> **状态**: 与当前代码一致。v0.1（2026-05-15）为设计草案，其中 3D 显示部分已作废，见第九章决策记录。

---

## 一、项目定位

参考 RTW Surround Sound Analyzer (SSA) / Immersive Sound Analyzer (ISA) 的**沉浸声空间分析插件**：把多声道音频实时映射成俯视声场图，输出声像重心（DMI）、幻像声源（PSI）、各声道电平与相位关系。

- 目标宿主格式：**VST3 + Standalone**（AU / AAX 未接入）
- 支持格式：5.1 / 5.1.4 / 7.1 / 7.1.4，其它离散多声道按位置降级映射
- **3D 球面显示不在本工程实现**，后续直接复用 Luminous 的成果

**核心原则**

1. DSP 算法与 GUI / 平台完全解耦：`ssa_dsp` 是零外部依赖的纯 C++17 静态库，不 `#include` 任何 JUCE 头文件
2. 只有 Wrapper 层链接 JUCE，因此 DSP 可闭源、可移植到鸿蒙 NDK
3. 视觉呈现是"单空间 + 可切换形态"，不做多视图同屏

---

## 二、总体结构

```
┌──────────────────────────────────────────────────────────┐
│  插件封装层  (src/plugin)                                 │
│  ┌────────────────────┐  ┌────────────────────────────┐  │
│  │  PluginProcessor   │  │  PluginEditor              │  │
│  │  总线布局 → 配置    │  │  三形态空间渲染 + 页签切换  │  │
│  │  引擎调度 / 直通    │  │  30 Hz 刷新 + 电平平滑      │  │
│  └─────────┬──────────┘  └──────────────┬─────────────┘  │
└────────────┼─────────────────────────────┼────────────────┘
             │                             │
┌────────────▼─────────────────────────────▼────────────────┐
│  DSP 内核  (src/dsp，纯 C++17，零外部依赖)                 │
│  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────────┐ │
│  │ router   │ │ loudness │ │   ssa    │ │    meter     │ │
│  │ 通道配置  │ │ BS.1770-5│ │ 2D 声场  │ │ 8 种刻度     │ │
│  │ JSON 解析 │ │ M/S/I/TP │ │ PSI/DMI  │ │ 弹道/Hold    │ │
│  └──────────┘ └──────────┘ └────┬─────┘ └──────────────┘ │
│  ┌──────────┐ ┌──────────┐      │        ┌──────────────┐ │
│  │  core    │ │  view    │◀─────┘        │ Spherical    │ │
│  │ FFT/滤波 │ │ 空间映射  │               │ EnergyEngine │ │
│  │ 数学     │ │ 三形态    │               │ （保留不用）  │ │
│  └──────────┘ └──────────┘               └──────────────┘ │
└───────────────────────────────────────────────────────────┘
```

`view` 是这一版新增的层：把"某个声道在某个空间里有声压级"翻译成平面坐标。它不画图（不依赖 JUCE），只算几何，因此可以单测。

---

## 三、模块清单与实现状态

| 模块 | 职责 | 状态 |
|------|------|------|
| `core/FFTEngine` | radix-2 复 FFT、Hann 窗、幅度谱 | ✅ |
| `core/FilterEngine` | 两级 Biquad：预滤波 + RLB 加权（BS.1770 K 加权） | ✅ |
| `core/MathUtils` | dB/线性换算、LUFS 换算、3 次插值（TruePeak 辅助） | ✅ |
| `router/MultichannelRouter` | 4 种默认配置 + 按层分发缓冲 | ✅ |
| `router/JsonConfigParser` | 手写极简 JSON 解析（零依赖），解析通道配置 schema | ✅ |
| `loudness/LoudnessEngine` | Momentary(400ms)/ShortTerm(3s)/Integrated(带门限)/TruePeak/各声道加权 | ✅ 算法完成，**未接 UI** |
| `ssa/SSA2DEngineBase` | 逐块 RMS → 电平向量、PSI、DMI、成对相位相关 | ✅ |
| `ssa/MiddleEngine` / `TopEngine` | 只是配置特化，共用基类 | ✅ |
| `ssa/SphericalEnergyEngine` | 球面高斯能量场（256×128） | ⚠️ 代码保留，**已停止每块调用**，等 Luminous |
| `meter/MeterEngine` + `scales/*` | 策略模式，8 种刻度（SamplePeak/TruePeak/VU/RMS/LUFS-M/DIN/BBC/dBFS-10ms） | ✅ 引擎完成，**未接 UI** |
| `view/RoomLayout` | 三种空间形态的坐标映射 | ✅ |
| `plugin/PluginProcessor` | 总线布局 → 配置、引擎调度、音频直通 | ✅ |
| `plugin/PluginEditor` | 单空间渲染、三形态页签、电平平滑、读数 | ✅ |
| APVTS 参数 / 状态持久化 | 格式切换、视图选择、叠加开关 | ⬜ 未做（`getStateInformation` 仍是 TODO） |
| 对象音频（ADM） | 对象渲染为 Bed 后再分析 | ⬜ 不做（超出范围） |

---

## 四、命名约定

- **Middle Layer**：中间层（原 Bed），L/R/C/LFE/Ls/Rs 等水平面声道
- **Top Layer**：上层（原 Height），Tfl/Tfr/Trl/Trr
- **space / space mode**：呈现形态，不是物理布局；物理布局叫 layout
- 类名 `PascalCase`，接口前缀 `I`，成员 `m_`，函数 `camelCase`，常量 `UPPER_SNAKE_CASE`，文件名随类名

---

## 五、核心数据结构

```cpp
// 单个声道的空间分析结果
struct SpatialVector2D { float azimuth, radius, spl; };  // radius: 0..1，-60 dBFS 为 0

// 幻像声源 / 声像重心
struct PhantomSourceIndicator { float position, width; };  // position -1..+1 (L..R)
struct DominanceIndicator { float x, y; };                 // -1..+1，x 右、y 前

struct SpatialData2D {
    std::vector<SpatialVector2D> channelVectors;   // 顺序与 LayerConfig::channels 一致
    PhantomSourceIndicator psi;
    DominanceIndicator dmi;
    float totalLoudness;   // 预留（LUFS 未接入）
    float totalSPL;        // 逐块总声压级
    std::map<std::string, float> phaseCorrelations;  // key: "L-R"
};
```

视图层新增（`view/RoomLayout.h`）：

```cpp
enum class SpaceMode { SquareRoom, PolarRings, PolygonRoom };

struct Vec2 { float x, y; };            // 归一化平面：+x 右，+y 前，|v|==1 即满刻度

struct PlacedChannel { std::string id; Vec2 pos; float level; float spl; };

struct LayerPlacement {
    std::vector<PlacedChannel> perimeter;  // 轮廓顶点，从前方向顺时针
    std::vector<PlacedChannel> extras;     // LFE 等非方向性标记
    std::vector<Vec2> nominal;             // 满刻度参考轮廓
};
```

**电平到半径的映射**：`radius = (spl + 60) / 60`，钳位 0..1。即 0 dBFS 打满外圈，-60 dBFS 及以下收成一点。三种形态共用这一个映射，所以"满刻度"在每种空间里的位置都可以用参考轮廓/参考圆读出来。

---

## 六、通道配置与总线映射

配置文件仍是 JSON（`schema_version 1.0`），`layers.middle` / `layers.top` 各自带 `channels[{id,name,azimuth,elevation,type}]` 与 `phantom_pairs`。

这一版修掉了旧实现的隐患：**不再按"声道数猜格式"**。`prepareToPlay` 读宿主实际总线布局，精确匹配到四个内置配置之一：

| 宿主总线 | 使用配置 | 声道 ID 顺序（按总线） |
|----------|----------|------------------------|
| 7.1.4 (12ch) | `buildDefaultConfig714()` | L R C LFE Lss Rss Lsr Rsr Tfl Tfr Trl Trr |
| 5.1.4 (10ch) | `buildDefaultConfig514()` | L R C LFE Ls Rs Tfl Tfr Trl Trr |
| 7.1 (8ch)  | `buildDefaultConfig71()` | L R C LFE Lss Rss Lsr Rsr |
| 其它       | `buildDefaultConfig51()` | L R C LFE Ls Rs，多余声道记 `Ch{n}` |

注意：配置里声道的**声明顺序**（如 5.1.4 是 L C R LFE Rs Ls）与总线顺序不同，引擎按 **ID 字符串**匹配，不靠索引对齐。这是正确的做法，别改回去。

---

## 七、技术栈

| 层级 | 桌面端 | 鸿蒙端（规划） |
|------|--------|----------------|
| 插件格式 | VST3 / Standalone（JUCE 8.0.12） | 独立 App，无插件宿主 |
| GUI | JUCE Graphics（纯 2D） | ArkUI Canvas |
| DSP | C++17，零外部依赖 | C++17 NDK，同一份代码 |
| 构建 | CMake + VS 2026 (MSVC 14.51) | DevEco + CMake |
| 音频 IO | JUCE AudioProcessor | OHAudio |
| 桥接 | 无 | NAPI |
| 状态 | 目前无参数（APVTS 待接） | C++ 状态机 + ArkTS |

---

## 八、路线图与现状

| 阶段 | 内容 | 状态 |
|------|------|------|
| P1 | DSP 内核 + 单测 | ✅ 150 项断言全绿 |
| P2 | 2D 可视化（三形态、单空间、页签） | ✅ 已实现，待真机听感/观感验收 |
| P3 | 参数化：格式/视图/叠加进 APVTS + 状态持久化 | ⬜ 下一步 |
| P4 | 电平表与响度读数上屏（8 种表头、LUFS-I/S/M、TP） | ⬜ |
| P5 | 标准验收：EBU Tech 3341 矢量、libebur128 交叉 | ⬜ |
| P6 | 3D（Luminous 接入）/ AU / AAX / 鸿蒙 | ⬜ |
| P7 | 预设系统、授权、9.1.6 与 22.2 | ⬜ |

---

## 九、关键决策记录

| 决策 | 状态 | 理由 |
|------|------|------|
| 2D 分层显示（非真 3D） | ✅ 维持 | RTW 现有产品同为 2D，3D 认知负荷高 |
| **3D 球面显示交由 Luminous** | 🔄 2026-12 变更 | 自研成本高、收益不确定；`SphericalEnergyEngine` 保留代码但停止每块计算（原先每块约 3 万次指数运算，白烧 CPU） |
| **同一空间内中层/上层异色叠加，不做双窗** | 🔄 2026-12 变更 | 两窗并列时人眼要来回比对；叠在同一空间可直接看层间能量关系 |
| **空间形态可切换（方角房/极坐标/多边形），页签式不同时显示** | 🔄 2026-12 新增 | 单一形态无法同时满足"复刻 RTW 熟悉感"和"随声道数自适应" |
| 多边形形态按声道数取正多边形（4→四边形、6→正六边形） | ✅ 新增 | 直接把 ITU 方位角（±30/±110、±30/±90/±150）画出来是梯形，不像"房间"；吸附成正多边形更像物理房间，且自然随声道数生长 |
| C 声道作为屋顶顶点，且电平一致时不额外顶起 | ✅ 新增 | 顶点半径与其他声道用同一映射，等电平时落在同一圆周，避免主观夸大中置 |
| Middle/Top 命名（不用 Bed/Height） | ✅ 维持 | 更准确反映物理位置 |
| 层间相关器暂不开发 | ✅ 维持 | 人耳对垂直方向相关性不敏感 |
| 对象音频先渲染为床再分析 | ✅ 维持 | BS.1770 的对象处理前提 |
| JSON 驱动通道配置 | ✅ 维持 | 新增格式不改代码 |

---

## 十、风险与注意事项

1. **JUCE 许可**：年收入 > 50K USD 需 Indie（$40/月）或 Pro（$130/月）；当前 DSP 与 Wrapper 严格分离，DSP 可闭源
2. **AAX**：需 Avid SDK 与认证，Pro Tools HDX 对 16+ 通道有特殊要求
3. **构建工具链**：构建目录由 VS 自带 CMake 4.3.x 生成，若用 PATH 上的 4.4.x 重配会报 `No preprocessor test for "PellesC"`。固定用 VS 自带那份
4. **相位相关配色**：绿正/黄弱/红负是行业惯例，但具体色值需自定以避开 RTW 视觉资产
5. **`totalLoudness` 目前恒为 0**：LUFS 引擎没接进来，UI 千万别读它当响度显示
6. **无版本控制历史之前的老代码**：2026-12-08 才 `git init`，此前改动无可追溯记录
7. **多副本同名插件**：系统里曾同时存在 32 位旧装（`Program Files (x86)\VSTPlugIns`）与 64 位新装，Reaper 按文件名解析会撞上旧的那份。已清理，日后发布前务必确认只剩 `Common Files\VST3`
8. **JUCE 字符串编码**：`juce::String(const char*)` 走 `CharPointer_ASCII`，一个字节当一个字符，中文必须 `juce::String::fromUTF8()` 包装，否则屏幕上出现 "ä¸­å±" 式乱码（2026-12-09 实测；`PluginEditor.cpp` 里统一由辅助函数 `utf8()` 处理）
9. **宿主总线布局**：Reaper 的多声道 VST3 轨以"离散 N 声道"上报，`== create7point1point4()` 判定不成立。`applyBusLayout()` 已改为先精确匹配、再按声道数兜底（12→7.1.4 / 10→5.1.4 / 8→7.1 / 其余→5.1）

---

## 十一、线程模型

音频线程与消息线程之间只允许有一条通道：`PluginProcessor::tryGetSnapshot()` 和 `getChannelConfigCopy()`。

- 音频线程在 `processBlock` 内把引擎结果取到局部变量，再用 `SpinLock::ScopedTryLockType` 与成员 `swap`（O(1)、不分配）。抢不到锁就跳过这一块发布，**绝不阻塞**。
- 编辑器每 1/30 秒用 `ScopedTryLockType` 拷出 `m_middleSnap / m_topSnap / m_configSnap`；`paint()` 只读这三个副本，任何时候都不引用 processor 的内部对象。
- `applyBusLayout()` 改写 `m_channelConfig / m_busChannelIds` 时持同一把锁。

**硬性约束**：`SpatialData2D` 内含 `std::map`，任何"把 const 引用直接交给 UI"的写法都会在音频线程赋值时崩溃。2026-12-09 实测：Reaper 7.7.3 插入插件即 `0xc0000005`，故障偏移 `ImmersiveSSA.vst3+0xEC38FC`，PDB 解析落在 `MSVC/.../xtree:1698`（`std::_Tree` 遍历）。修复前 `getMiddleData()` 返回内部引用就是元凶。
