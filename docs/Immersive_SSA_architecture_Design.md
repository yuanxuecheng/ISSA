
architecture_doc = """# Immersive SSA 音频插件项目架构文档

> **项目代号**: Immersive-SSA-Plugin  
> **版本**: v0.1 (架构设计阶段)  
> **日期**: 2026-05-15  
> **目标平台**: Windows / macOS (VST3/AU/AAX) + HarmonyOS (独立 App)

---

## 一、项目定位

开发一款参考 RTW Surround Sound Analyzer (SSA) 的音频分析插件，支持传统环绕声（5.1/7.1）和三维声（5.1.4/7.1.4 等）的 2D 分层可视化显示。

**核心原则**：
- DSP 算法与平台/GUI 完全解耦
- 模块化设计，支持未来功能扩展
- 先实现 2D 分层显示，3D 显示和对象音频处理作为预留

---

## 二、三层架构

```
┌─────────────────────────────────────────────────────────┐
│                    插件封装层 (Plugin Wrapper)            │
│  ┌─────────┐  ┌─────────┐  ┌─────────┐  ┌─────────────┐ │
│  │  VST3   │  │   AU    │  │   AAX   │  │ HarmonyOS   │ │
│  │ Wrapper │  │ Wrapper │  │ Wrapper │  │    App      │
│  │ (JUCE)  │  │ (JUCE)  │  │ (JUCE)  │  │ (ArkTS+NDK) │ │
│  └────┬────┘  └────┬────┘  └────┬────┘  └──────┬──────┘ │
│       └─────────────┴─────────────┘              │        │
│                    │                             │        │
│              统一调用 DSP Core                   │        │
│                    │                             │        │
│              ┌─────┴─────┐                       │        │
│              ▼           ▼                       ▼        │
│       ┌──────────┐ ┌──────────┐          ┌──────────┐   │
│       │ JUCE GUI │ │ JUCE GUI │          │ ArkUI    │   │
│       │ 2D分层   │ │ 参数面板  │          │ Canvas   │   │
│       │ 渲染器   │ │          │          │ 2D渲染   │   │
│       └──────────┘ └──────────┘          └──────────┘   │
└─────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────┐
│                  平台适配层 (Platform Abstraction)       │
│  ┌─────────────────────────────────────────────────────┐  │
│  │              JUCE Framework (Win/Mac)                │  │
│  │  - AudioProcessor / AudioProcessorEditor             │  │
│  │  - AudioProcessorValueTreeState (APVTS)              │  │
│  │  - OpenGLRenderer / Graphics (GUI)                 │  │
│  │  - CMake 构建系统                                    │  │
│  └─────────────────────────────────────────────────────┘  │
│  ┌─────────────────────────────────────────────────────┐  │
│  │           HarmonyOS NDK + ArkTS (鸿蒙)               │  │
│  │  - OHAudio C++ API (音频输入)                        │  │
│  │  - Node-API (NAPI) 跨语言桥接                        │  │
│  │  - ArkUI Canvas 2D 渲染                              │  │
│  │  - DevEco Studio + CMake                             │  │
│  └─────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────┐
│              DSP 核心引擎层 (DSP Core Engine)            │
│                    C++17 标准库，零外部依赖               │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌────────┐ │
│  │ Multich  │  │ Loudness │  │  SSA 2D  │  │ SSA 2D │ │
│  │ Router   │  │ Engine   │  │ Middle   │  │  Top   │ │
│  │ (2-16ch) │  │(1770-5)  │  │ Engine   │  │ Engine │ │
│  └──────────┘  └──────────┘  └──────────┘  └────────┘ │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐              │
│  │   FFT    │  │  Filter  │  │  Meter   │  (预留模块)   │
│  │ Engine   │  │ Engine   │  │ Engine   │              │
│  └──────────┘  └──────────┘  └──────────┘              │
└─────────────────────────────────────────────────────────┘
```

---

## 三、模块详细定义

### 3.1 已确认开发模块

| 模块名 | 职责 | 输入 | 输出 | 依赖 |
|--------|------|------|------|------|
| `MultichannelRouter` | 通道路由与格式管理 | 原始音频缓冲区 + JSON 配置 | 按层分组的音频缓冲区 | 无 |
| `LoudnessEngine` | 响度计算 (ITU-R BS.1770-5 Annex 3) | 分组音频缓冲区 | LUFS / SPL / TruePeak | `CoreDSP` |
| `MiddleEngine` | 中间层 (5.1/7.1) 2D SSA 分析 | 中间层音频缓冲区 | SpatialData2D (向量/PSI/DMI) | `LoudnessEngine` |
| `TopEngine` | 上层 (5.1.4/7.1.4) 2D SSA 分析 | 上层音频缓冲区 | SpatialData2D (向量/PSI/DMI) | `LoudnessEngine` |
| `CoreDSP` | FFT/滤波器/数学工具 | 音频采样 | 频谱/滤波后数据 | 无 |

### 3.2 预留模块（暂不实现，保留接口）

| 模块名 | 预留原因 | 预计开发阶段 |
|--------|---------|-------------|
| `SSA3DEngine` | 真 3D 球体显示 | Phase 5+ |
| `InterLayerCorrelator` | 层间相关性缺乏明确感知意义 | 暂不开发 |
| `ObjectAudioParser` | 对象音频需先渲染为 Bed 格式 (ITU 1770-5 规定) | 依赖生态成熟 |
| `RTAEngine` | 实时频谱分析，非 SSA 核心 | 后续扩展 |
| `RadarEngine` | 响度雷达图 | 后续扩展 |

---

## 四、命名规范

### 4.1 模块命名
- **Middle Layer**: 中间层（原 Bed Layer），包含传统环绕声 L/R/C/LFE/Ls/Rs 等
- **Top Layer**: 上层（原 Height Layer），包含 Tfl/Tfr/Trl/Trr 等高度声道
- **LoudnessEngine**: 响度引擎，严格遵循 ITU-R BS.1770-5 Annex 3

### 4.2 代码命名风格
- 类名: `PascalCase` (如 `MiddleEngine`, `SpatialData2D`)
- 接口: 前缀 `I` (如 `ISSA2DEngine`)
- 成员变量: `m_` 前缀 (如 `m_sampleRate`)
- 函数: `camelCase` (如 `processBlock()`, `getSpatialData()`)
- 常量/枚举: `UPPER_SNAKE_CASE`
- 文件名: 与类名一致 (如 `MiddleEngine.h` / `MiddleEngine.cpp`)

---

## 五、核心数据结构

### 5.1 SpatialData2D (空间分析数据)

```cpp
struct SpatialVector2D {
    float azimuth;      // 方位角 -180° ~ +180°
    float radius;       // 距离/强度 (0.0 ~ 1.0)
    float spl;          // 声压级 (dB)
};

struct PhantomSourceIndicator {
    float position;     // 声像位置 (-1.0 ~ +1.0, L/R)
    float width;        // 声像宽度 (0.0 ~ 1.0)
};

struct DominanceIndicator {
    float x;            // X 坐标 (-1.0 ~ +1.0)
    float y;            // Y 坐标 (-1.0 ~ +1.0)
};

struct SpatialData2D {
    std::vector<SpatialVector2D> channelVectors;  // 各声道向量
    PhantomSourceIndicator psi;                   // 幻象声源指示
    DominanceIndicator dmi;                       // 主导指示器
    float totalLoudness;                          // 总响度 (LUFS)
    float totalSPL;                               // 总声压级 (dB)
};
```

### 5.2 通道配置 JSON Schema

```json
{
  "schema_version": "1.0",
  "format": "7.1.4",
  "standard": "ITU-R BS.1770-5",
  "annex": "Annex 3",
  "channel_weighting": "BS.2051 System B",
  "layers": {
    "middle": {
      "name": "Middle Layer",
      "channels": [
        {"id": "L",   "name": "Left",         "azimuth": -30,  "elevation": 0},
        {"id": "R",   "name": "Right",        "azimuth": 30,   "elevation": 0},
        {"id": "C",   "name": "Center",       "azimuth": 0,    "elevation": 0},
        {"id": "LFE", "name": "LFE",          "azimuth": 0,    "elevation": 0, "type": "lfe"},
        {"id": "Lss", "name": "Left Surround", "azimuth": -110, "elevation": 0},
        {"id": "Rss", "name": "Right Surround", "azimuth": 110,  "elevation": 0},
        {"id": "Lsr", "name": "Left Rear",    "azimuth": -150, "elevation": 0},
        {"id": "Rsr", "name": "Right Rear",   "azimuth": 150,  "elevation": 0}
      ],
      "phantom_pairs": [["L","R"], ["Lss","Rss"], ["Lsr","Rsr"]]
    },
    "top": {
      "name": "Top Layer",
      "channels": [
        {"id": "Tfl", "name": "Top Front Left",  "azimuth": -45,  "elevation": 45},
        {"id": "Tfr", "name": "Top Front Right", "azimuth": 45,   "elevation": 45},
        {"id": "Trl", "name": "Top Rear Left",   "azimuth": -135, "elevation": 45},
        {"id": "Trr", "name": "Top Rear Right",  "azimuth": 135,  "elevation": 45}
      ],
      "phantom_pairs": [["Tfl","Tfr"], ["Trl","Trr"]]
    }
  }
}
```

---

## 六、技术栈确认

| 层级 | 桌面端 (Win/macOS) | 鸿蒙端 (HarmonyOS) |
|------|-------------------|-------------------|
| **插件格式** | VST3 / AU / AAX (JUCE 封装) | 独立 App (无插件宿主) |
| **GUI 框架** | JUCE Graphics (纯 2D) | ArkUI Canvas (纯 2D) |
| **DSP 核心** | C++17 标准库 | C++17 NDK (共享代码) |
| **构建系统** | CMake + JUCE | DevEco Studio + CMake |
| **音频 I/O** | JUCE AudioProcessor | OHAudio C++ API |
| **跨语言桥接** | 无需 (纯 C++) | Node-API (NAPI) |
| **状态管理** | JUCE APVTS | ArkTS AppStorage + C++ 状态机 |
| **响度标准** | ITU-R BS.1770-5 Annex 3 | ITU-R BS.1770-5 Annex 3 |

---

## 七、开发路线图

### Phase 1: DSP Core (4-5 周)
- [ ] 搭建 C++ 项目骨架 (CMake, 零外部依赖)
- [ ] 实现 `CoreDSP` (FFT, 滤波器, 数学工具)
- [ ] 实现 `MultichannelRouter` (JSON 配置解析, 通道分组)
- [ ] 实现 `LoudnessEngine` (ITU-R BS.1770-5 Annex 3)
- [ ] 实现 `MiddleEngine` (传统环绕声 2D SSA)
- [ ] 实现 `TopEngine` (上层 2D SSA)
- [ ] 单元测试覆盖所有 DSP 模块

### Phase 2: JUCE 插件封装 (3-4 周)
- [ ] 集成 JUCE 框架 (CMake 构建)
- [ ] 实现 `AudioProcessor` + `AudioProcessorEditor`
- [ ] 2D 分层 GUI 设计 (Middle/Top 上下排列)
- [ ] APVTS 参数绑定 (格式切换, 加权滤波器选择)
- [ ] 适配 VST3 / AU / AAX 导出
- [ ] 性能优化 (SIMD, 60fps 刷新)

### Phase 3: 鸿蒙端适配 (2-3 周)
- [ ] DSP Core 编译为鸿蒙 NDK 库
- [ ] NAPI 接口封装 (暴露到 ArkTS)
- [ ] ArkUI Canvas 2D 渲染 (双层显示)
- [ ] OHAudio 音频输入集成
- [ ] 应用打包与测试

### Phase 4: 迭代优化 (持续)
- [ ] 新增格式支持 (9.1.6, 22.2 等)
- [ ] GUI 精细调整 (响应式布局, 高 DPI)
- [ ] 预设系统 (保存/加载用户配置)
- [ ] 授权与许可证系统 (模块解锁)

### Phase 5+: 预留功能 (待定)
- [ ] 真 3D 显示 (SSA3DEngine)
- [ ] 对象音频支持 (ObjectAudioParser)
- [ ] 层间相关器 (InterLayerCorrelator, 如感知研究支持)
- [ ] RTA / Radar 模块

---

## 八、关键设计决策记录

| 决策 | 状态 | 理由 |
|------|------|------|
| 2D 分层显示 (非 3D) | ✅ 确认 | RTW 现有产品同样采用 2D，且 3D 显示认知负荷高 |
| Middle/Top 命名 | ✅ 确认 | 更准确反映物理位置，预留 Bottom Layer 扩展空间 |
| 层间相关器暂不开发 | ✅ 确认 | 人耳难以感知垂直方向声道相关性 (HRTF 频谱线索主导) |
| 对象音频暂不处理 | ✅ 确认 | ITU 1770-5 规定对象内容需先渲染为声道格式再测响度 |
| JUCE 作为桌面端框架 | ✅ 确认 | 行业事实标准，原生支持 VST3/AU/AAX |
| 鸿蒙端为独立 App | ✅ 确认 | 专业音频宿主暂无鸿蒙版本，OHAudio 提供音频输入 |
| JSON 驱动通道配置 | ✅ 确认 | 新增格式无需改代码，用户可自定义映射 |

---

## 九、风险与注意事项

1. **JUCE 许可证**: 年收入 > 50K USD 需购买 Indie ($40/月) 或 Pro ($130/月) 许可证
2. **AAX 认证**: 需 Avid AAX SDK 和官方认证流程，Pro Tools HDX 对 16+ 通道需特殊处理
3. **鸿蒙 WebGL 性能**: 本方案使用纯 2D Canvas，规避此风险
4. **BS.1770-5 Annex 3 加权**: 需严格实现 BS.2051 各 System (B/H/D/J) 的通道加权系数
5. **相位相关颜色编码**: 绿(正相关) / 黄(弱相关) / 红(负相关)，需符合 RTW 视觉规范

---

## 十、协作方式

- **开发工具**: VS Code + Kimi Code 插件
- **代码传递**: 我生成代码 → 保存到 `/mnt/agents/output/` → 你下载到本地项目
- **问题反馈**: 你粘贴代码/错误日志 → 我分析并给出修复方案
- **迭代周期**: 按 Phase 推进，每 Phase 结束时进行代码审查

---

*本文档为架构设计阶段结论，后续开发中可根据实际情况调整。*
"""

# 保存到输出目录
output_path = "/mnt/agents/output/Immersive_SSA_Architecture_Design_v0.1.md"
with open(output_path, "w", encoding="utf-8") as f:
    f.write(architecture_doc)

print(f"架构文档已保存: {output_path}")
print(f"文件大小: {len(architecture_doc)} 字符")