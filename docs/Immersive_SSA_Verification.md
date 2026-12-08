
verification_doc = """# Immersive SSA Phase 1 验证路线文档

> **版本**: v1.0  
> **日期**: 2026-05-15  
> **目标**: 在不购买 JUCE 商业许可证的前提下，完成 DSP Core 开发并验证产品核心能力  
> **前提**: Phase 1 的 DSP Core 为纯 C++17 标准库实现，零外部依赖

---

## 一、验证策略总览

```
┌─────────────────────────────────────────────────────────────┐
│                    验证路线全景图                              │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  阶段1: 离线验证 (Week 1-2)                                  │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────────┐ │
│  │ DSP Core    │───→│ WAV 分析器  │───→│ Python 可视化   │ │
│  │ (C++17)     │    │ (CLI)       │    │ (matplotlib)    │ │
│  └─────────────┘    └─────────────┘    └─────────────────┘ │
│         ↓                                                    │
│  阶段2: 算法正确性验证 (Week 3)                                │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────────┐ │
│  │ EBU Tech    │───→│ libebur128  │───→│ IEM Plugin      │ │
│  │ 3341 测试   │    │ 交叉验证    │    │ Suite 交叉验证  │ │
│  │ 矢量文件    │    │             │    │                 │ │
│  └─────────────┘    └─────────────┘    └─────────────────┘ │
│         ↓                                                    │
│  阶段3: 实时验证 (Week 4)                                      │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────────┐ │
│  │ RtAudio     │───→│ 实时 CLI    │───→│ Dante VSC       │ │
│  │ (音频 I/O)  │    │ (数值输出)  │    │ (多通道输入)    │ │
│  └─────────────┘    └─────────────┘    └─────────────────┘ │
│         ↓                                                    │
│  阶段4: 插件宿主验证 (Week 5)                                  │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────────┐ │
│  │ JUCE GPL    │───→│ VST3 验证   │───→│ Reaper 宿主     │ │
│  │ (内部测试)  │    │ 插件        │    │ (免费使用)      │ │
│  └─────────────┘    └─────────────┘    └─────────────────┘ │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

---

## 二、阶段详细方案

### 阶段 1：离线验证 (Week 1-2)

**目标**：在不涉及任何音频 I/O 的情况下，验证 DSP Core 算法逻辑。

#### 2.1.1 技术栈

| 组件 | 选型 | 许可证 | 用途 |
|------|------|--------|------|
| 音频文件读取 | dr_wav (单头文件) | MIT | 读取 WAV 文件到内存缓冲区 |
| 数据输出 | nlohmann/json (单头文件) | MIT | 输出结构化分析结果 |
| 可视化 | Python + matplotlib | 免费 | 绘制 SSA 2D 图、响度曲线 |
| 构建系统 | CMake | 免费 | 跨平台编译 |

#### 2.1.2 最小可执行程序架构

```
ssa_analyzer/
├── CMakeLists.txt
├── src/
│   ├── main.cpp              # CLI 入口
│   ├── WavReader.h/.cpp      # dr_wav 封装
│   ├── JsonExporter.h/.cpp   # 结果导出
│   └── dsp/                  # DSP Core (Phase 1 成果)
│       ├── CoreDSP/
│       ├── MultichannelRouter/
│       ├── LoudnessEngine/
│       ├── MiddleEngine/
│       └── TopEngine/
└── scripts/
    └── visualize.py          # Python 可视化脚本
```

#### 2.1.3 命令行接口设计

```bash
# 基础用法
./ssa_analyzer input.wav --format 7.1.4 --output result.json

# 可选参数
--format        通道格式 (5.1, 7.1, 5.1.4, 7.1.4)
--config        自定义 JSON 通道配置文件
--loudness      仅输出响度数据
--spatial       仅输出空间分析数据
--frame-size    分析帧大小 (默认 1024)
--hop-size      帧移 (默认 512)
```

#### 2.1.4 输出 JSON 结构示例

```json
{
  "metadata": {
    "input_file": "test_7.1.4.wav",
    "format": "7.1.4",
    "sample_rate": 48000,
    "duration_seconds": 60.0,
    "frame_size": 1024,
    "hop_size": 512
  },
  "global": {
    "integrated_lufs": -23.0,
    "max_momentary_lufs": -19.5,
    "max_short_term_lufs": -21.2,
    "true_peak_max_db": -0.1
  },
  "frames": [
    {
      "timestamp_ms": 0,
      "middle": {
        "vectors": [
          {"channel": "L", "azimuth": -30, "radius": 0.85, "spl": -24.2},
          {"channel": "R", "azimuth": 30, "radius": 0.85, "spl": -24.2},
          {"channel": "C", "azimuth": 0, "radius": 1.0, "spl": -22.0}
        ],
        "psi": {"position": 0.0, "width": 0.15},
        "dmi": {"x": 0.02, "y": 0.0},
        "layer_loudness_lufs": -23.5
      },
      "top": {
        "vectors": [
          {"channel": "Tfl", "azimuth": -45, "radius": 0.6, "spl": -28.0},
          {"channel": "Tfr", "azimuth": 45, "radius": 0.6, "spl": -28.0}
        ],
        "psi": {"position": 0.0, "width": 0.3},
        "dmi": {"x": 0.0, "y": 0.1},
        "layer_loudness_lufs": -30.0
      }
    }
  ]
}
```

#### 2.1.5 Python 可视化脚本功能

```python
# visualize.py 核心功能

1. 响度曲线图
   - 时间轴 vs Integrated/Momentary/Short-term LUFS
   - 叠加 True Peak 曲线

2. SSA 2D 分层声场图 (每帧一张，可导出 GIF/视频)
   - Middle Layer: 俯视图，声道位置用圆点表示
   - Top Layer: 俯视图，声道位置用三角表示
   - 向量长度 = radius (强度)
   - 向量方向 = azimuth (方位角)
   - PSI 用椭圆表示 (位置 + 宽度)
   - DMI 用十字准星表示

3. 统计汇总表
   - 各声道平均 SPL
   - PSI 位置分布直方图
   - DMI 轨迹图
```

---

### 阶段 2：算法正确性验证 (Week 3)

**目标**：确保响度和空间分析算法符合国际标准。

#### 2.2.1 响度引擎验证

| 验证项 | 方法 | 通过标准 |
|--------|------|----------|
|  Integrated LUFS | EBU Tech 3341 测试矢量 seq-3341-*.wav | 与官方值误差 ≤ ±0.1 LUFS |
|  Momentary LUFS | seq-3342-*.wav (门限测试) | 符合 EBU R128 门限行为 |
|  True Peak | seq-3341-6.wav (4x 插值测试) | 峰值检测精度 ≤ ±0.1 dB |
|  多通道加权 | 自定义测试信号 + 手动计算 | 与 BS.2051 加权系数一致 |

**参考实现对比**：
- [libebur128](https://github.com/jiixyj/libebur128) (MIT 许可) —— C 语言参考实现
- [ffmpeg loudnorm](https://ffmpeg.org/ffmpeg-filters.html#loudnorm) —— 命令行对比工具
- [YouLean Loudness Meter](https://youlean.co/youlean-loudness-meter/) (免费版) —— GUI 交叉验证

#### 2.2.2 空间分析验证

| 测试信号 | 预期输出 | 验证方法 |
|----------|----------|----------|
| 单声道 1kHz → L 声道 | azimuth = -30°, radius ≈ 1.0 | 检查 JSON 输出 |
| 单声道 1kHz → R 声道 | azimuth = +30°, radius ≈ 1.0 | 检查 JSON 输出 |
| 同相立体声 L=R | PSI.position = 0.0, PSI.width ≈ 0 | 检查 PSI 输出 |
| 反相立体声 L=-R | PSI.position = 0.0, 相关性提示异常 | 检查相关性标记 |
| 仅 C 声道 | DMI.x ≈ 0, DMI.y ≈ 0 | 检查 DMI 输出 |
| 仅 Lss 声道 | DMI.x < -0.5, DMI.y ≈ 0 | 检查 DMI 输出 |

**交叉验证工具**：
- [IEM Plug-in Suite](https://plugins.iem.at/) (GPL v3) —— 开源空间音频插件，含 Meter 和 Analyzer
- [SoundField by RØDE](https://rode.com/en/software/soundfield) (免费) —— 商业级 Ambisonic 分析

---

### 阶段 3：实时验证 (Week 4)

**目标**：验证 DSP Core 在实时音频流中的性能和稳定性。

#### 2.3.1 技术栈

| 组件 | 选型 | 许可证 | 用途 |
|------|------|--------|------|
| 实时音频 I/O | RtAudio | MIT | 跨平台音频输入输出 |
| 替代方案 | PortAudio | MIT | 若 RtAudio 兼容性不佳 |
| 多通道路由 | Dante Virtual Soundcard | 14 天试用 | 16+ 通道测试 |
| 替代方案 | BlackHole (macOS) / VB-Cable (Win) | 免费 | 虚拟音频路由 |

#### 2.3.2 实时命令行程序设计

```bash
# 实时分析
./ssa_realtime --device 0 --channels 12 --format 7.1.4

# 输出示例 (终端刷新，类似 htop)
┌─────────────────────────────────────────┐
│ Immersive SSA Realtime Analyzer         │
│ Device: Dante Virtual Soundcard @ 48kHz│
│ Format: 7.1.4 | Channels: 12            │
├─────────────────────────────────────────┤
│ [Middle Layer]                          │
│ LUFS: -23.5  | SPL: -24.2 dB            │
│ PSI:  0.02  | Width: 0.12               │
│ DMI:  X=0.01 Y=-0.02                    │
├─────────────────────────────────────────┤
│ [Top Layer]                             │
│ LUFS: -30.1  | SPL: -31.0 dB            │
│ PSI:  0.00  | Width: 0.25               │
│ DMI:  X=0.00 Y=0.05                     │
├─────────────────────────────────────────┤
│ Performance: 0.8ms/frame | Drop: 0      │
└─────────────────────────────────────────┘
```

#### 2.3.3 性能基准

| 指标 | 目标值 | 测试方法 |
|------|--------|----------|
| 单帧处理延迟 | < 1ms @ 1024 samples | 内部计时 |
| CPU 占用率 | < 5% @ 48kHz/16ch | 系统监控 |
| 音频丢失 (Dropouts) | 0 @ 10分钟连续运行 | 长时间测试 |
| 内存占用 | < 50MB | 进程监控 |

---

### 阶段 4：插件宿主验证 (Week 5)

**目标**：在真实 DAW 环境中验证，为 Phase 2 做准备。

#### 2.4.1 JUCE GPL 验证插件

**关键原则**：
- 仅用于**内部测试**，不发布、不销售
- DSP Core 保持为**独立静态库**，不链接 JUCE
- 只有 Wrapper 层链接 JUCE，且按 GPL 开源

```
项目结构:
├── dsp_core/               # 闭源静态库 (C++17)
│   ├── CMakeLists.txt
│   └── src/                # Phase 1 所有 DSP 代码
├── juce_wrapper/           # GPL 开源
│   ├── CMakeLists.txt
│   └── src/
│       ├── PluginProcessor.h/.cpp    # JUCE AudioProcessor
│       └── PluginEditor.h/.cpp       # 最小 GUI (仅参数显示)
└── verify_vst3/            # 验证工具
    └── load_in_reaper.md   # 在 Reaper 中加载测试指南
```

#### 2.4.2 宿主环境

| 宿主 | 成本 | 用途 |
|------|------|------|
| **Reaper** | 免费 (名义 60 天试用，不强制) | 最佳 VST3 测试宿主，支持多通道 |
| **Tracktion Waveform Free** | 免费 | 替代宿主，验证兼容性 |
| **Ardour** | 开源 GPL | Linux 平台验证 |

#### 2.4.3 验证清单

- [ ] VST3 插件在 Reaper 中正常扫描加载
- [ ] 多通道输入正确路由到 Middle/Top 层
- [ ] 实时参数变化 (格式切换) 不导致爆音/崩溃
- [ ] 长时间播放 (30 分钟) 无内存泄漏
- [ ] 与 YouLean / iZotope Insight 并行运行，读数一致

---

## 三、零成本工具链汇总

| 类别 | 工具 | 许可证/成本 | 下载地址 |
|------|------|-------------|----------|
| **音频读取** | dr_wav | MIT | https://github.com/mackron/dr_libs |
| **JSON 处理** | nlohmann/json | MIT | https://github.com/nlohmann/json |
| **响度参考** | libebur128 | MIT | https://github.com/jiixyj/libebur128 |
| **空间参考** | IEM Plugin Suite | GPL v3 | https://plugins.iem.at/ |
| **实时 I/O** | RtAudio | MIT | https://github.com/thestk/rtaudio |
| **虚拟声卡** | Dante VSC | 14 天试用 | https://www.audinate.com/products/software/dante-virtual-soundcard |
| **虚拟声卡(Win)** | VB-Cable | 免费 | https://vb-audio.com/Cable/ |
| **虚拟声卡(macOS)** | BlackHole | 免费 | https://github.com/ExistentialAudio/BlackHole |
| **DAW 宿主** | Reaper | 免费试用 | https://www.reaper.fm/ |
| **DAW 宿主** | Tracktion Waveform Free | 免费 | https://www.tracktion.com/waveform-free |
| **DAW 宿主** | Ardour | 开源 GPL | https://ardour.org/ |
| **GUI 验证** | Dear ImGui | MIT | https://github.com/ocornut/imgui |
| **响度对比** | YouLean Meter | 免费版 | https://youlean.co/youlean-loudness-meter/ |

---

## 四、JUCE 许可证边界说明

### 4.1 DSP Core 保持闭源的条件

```
┌─────────────────────────────────────────┐
│           你的商业产品                   │
│  ┌─────────────────────────────────┐    │
│  │     DSP Core (C++17)            │    │
│  │     纯标准库，零外部依赖         │    │
│  │     ───────── 闭源静态库 ─────── │    │
│  └─────────────────────────────────┘    │
│              ↑                          │
│  ┌─────────────────────────────────┐    │
│  │     JUCE Wrapper (GPL)          │    │
│  │     链接 JUCE + DSP Core        │    │
│  │     ───────── 必须开源 ───────── │    │
│  └─────────────────────────────────┘    │
└─────────────────────────────────────────┘
```

**必须满足的条件**：
1. DSP Core 不 `#include` 任何 JUCE 头文件
2. DSP Core 不调用任何 JUCE API
3. DSP Core 通过纯 C/C++ 接口暴露给 Wrapper (如 C 风格函数指针或纯虚接口)
4. Wrapper 层单独仓库，GPL 开源，仅内部使用

### 4.2 商业化前的许可证升级路径

| 阶段 | JUCE 许可 | 成本 | 行动 |
|------|-----------|------|------|
| 开发/验证 | GPL v3 | ¥0 | 内部测试，不发布 |
| 个人年收入 <$50K | Personal | ¥0 | 可发布商业插件 |
| 个人/小团队 | Indie | $40/月 | 年收入 >$50K 后购买 |
| 公司/专业 | Pro | $130/月 | 需要 AAX 支持时购买 |

---

## 五、风险与应对

| 风险 | 可能性 | 应对方案 |
|------|--------|----------|
| EBU 测试矢量不通过 | 中 | 逐帧对比 libebur128，定位差异模块 |
| 实时性能不达标 | 低 | 启用 SIMD (SSE/AVX/NEON)，优化 FFT |
| Dante VSC 试用到期 | 高 | 改用 BlackHole/VB-Cable 做基础验证 |
| Reaper 试用提示 | 低 | 购买 $60 个人许可证 (性价比高) |
| JUCE GPL 污染担忧 | 低 | 严格分离 DSP Core 与 Wrapper 代码 |

---

## 六、里程碑检查点

| 检查点 | 交付物 | 通过标准 |
|--------|--------|----------|
| **Checkpoint 1** | WAV 分析器 + Python 可视化 | 能正确解析 7.1.4 WAV，输出合理 SSA 图 |
| **Checkpoint 2** | 响度算法验证报告 | EBU 3341 所有测试矢量通过，误差 ≤ ±0.1 LUFS |
| **Checkpoint 3** | 实时 CLI 程序 | 48kHz/16ch 连续运行 10 分钟无丢失 |
| **Checkpoint 4** | VST3 验证插件 | 在 Reaper 中加载，读数与 CLI 一致 |
| **Phase 1 完成** | 以上全部 + 代码审查 | 准备进入 Phase 2 (JUCE 商业封装) |

---

## 七、下一步行动

1. **立即执行**: 搭建 CMake 项目骨架，集成 dr_wav + nlohmann/json
2. **本周内**: 实现 WAV 读取 + JSON 导出框架
3. **下载准备**: EBU Tech 3341 测试矢量、libebur128 源码、YouLean Meter
4. **环境准备**: 安装 Reaper、Dante VSC (或 BlackHole/VB-Cable)

---

*本文档为 Phase 1 验证阶段的执行指南，后续可根据实际开发情况调整。*
"""

# 保存到输出目录
output_path = "/mnt/agents/output/Immersive_SSA_Phase1_Verification_Route_v1.0.md"
with open(output_path, "w", encoding="utf-8") as f:
    f.write(verification_doc)

print(f"验证路线文档已保存: {output_path}")
print(f"文件大小: {len(verification_doc)} 字符")