# ISA macOS 构建指南（VST3 / AU / Standalone）

> 版本：v1.1 ｜ 日期：2026-12-12 ｜ 对应代码：`main`（AU 已进 `FORMATS`）
>
> **状态**：GitHub Actions 已跑通全链路（run `48955153863`，`macos-latest` + AppleClang 21 + CMake 4.5.1）：配置 → 通用二元（arm64+x86_64）构建 → 171 项单测 → `auval` 报 **AU VALIDATION SUCCEEDED**（已设为硬门禁）→ 打包上传。**未验证的只剩"装进 Logic / Reaper 跑一遍"**：7.1.4 识别、中文字宽观感、多声道电平读数。
>
> Windows 上无法产出 macOS 二进制（需要 Xcode 工具链与 macOS SDK）。本文给"在 Mac 上一条命令出包"的路径，以及签名/公证步骤。

---

## 一、能出的三个格式，以及各自能进什么宿主

| 产物 | 扩展名 | 可加载的宿主 | 说明 |
|---|---|---|---|
| VST3 | `.vst3` | Reaper、Cubase、Nuendo、Studio One、Live、DaVinci Resolve | 和 Windows 侧同一套代码，跨平台一致 |
| AU | `.component` | Logic Pro、Live、Studio One、Reaper、MainStage | macOS 原生格式，Logic 只认 AU |
| Standalone | `.app` | 不适用 | 不装宿主也能看界面，调 DSP 时最省事 |

**Pro Tools 仍然进不去**：它只加载 AAX，需要 Avid 开发者账号 + AAX SDK + PACE 签名，是另一条线（见 `docs/ISA_User_Manual_zh.md` 第 10 节）。

---

## 二、已做的可移植性改动（本次提交）

1. **AU 进构建**：`src/plugin/CMakeLists.txt` 的 `FORMATS` 改为 `VST3 AU Standalone`，并补上 `BUNDLE_ID`、`VERSION`、`AU_MAIN_TYPE kAudioUnitType_Effect`。
2. **通用二元架构**：`src/CMakeLists.txt` 在 `APPLE` 下默认 `CMAKE_OSX_ARCHITECTURES="arm64;x86_64"`、`CMAKE_OSX_DEPLOYMENT_TARGET=11.0`，一个 bundle 同时跑 M 系列与 Intel。
3. **字体按平台选**（新增 `src/plugin/UiFonts.h`）：原来硬编码 `Microsoft YaHei UI`（macOS 上没有这个字体，中文会掉成方框）和 `Consolas`（LED 数字会变等比字体、跳动）。现在 Windows 用 YaHei UI / Consolas，macOS 用 PingFang SC / Menlo。
4. **一条命令构建**：`scripts/build-macos.sh`。
5. **CI**：`.github/workflows/macos-build.yml`，推 `main` 或手动触发即出 unsigned 三件套。

---

## 三、在 Mac 上构建

### 3.1 前提

```bash
xcode-select --install          # Xcode 命令行工具（首次会弹窗）
brew install cmake ninja        # 若没有 brew，见 https://brew.sh
```

JUCE 不进仓库，脚本会自动克隆 `8.0.12` 到 `third_party/JUCE`。

### 3.2 构建

```bash
git clone https://github.com/yuanxuecheng/ISSA.git
cd ISSA
chmod +x scripts/build-macos.sh
./scripts/build-macos.sh
```

脚本做的事：克隆 JUCE → CMake 配置（Release、arm64+x86_64、11.0+）→ 编译 `ssa_tests` / `ImmersiveSSA_VST3` / `ImmersiveSSA_AU` / `ImmersiveSSA_Standalone` → 跑单测（应为 171 passed）→ `lipo -archs` 打印架构。

常用变体：

```bash
CONFIG=Debug ./scripts/build-macos.sh                       # 调试版
ARCHS=arm64 ./scripts/build-macos.sh                        # 只出 Apple Silicon，构建快一半
CODESIGN_ID="Developer ID Application: XXX (TEAMID)" ./scripts/build-macos.sh   # 带签名
```

### 3.3 产物位置

```
src/build-macos/plugin/ImmersiveSSA_artefacts/Release/
├── VST3/ImmersiveSSA.vst3
├── AU/ImmersiveSSA.component
└── Standalone/ImmersiveSSA.app
```

`COPY_PLUGIN_AFTER_BUILD TRUE` 会自动装一份到用户目录：

```
~/Library/Audio/Plug-Ins/VST3/ImmersiveSSA.vst3
~/Library/Audio/Plug-Ins/Components/ImmersiveSSA.component
```

系统级安装（所有用户可见）则手动拷到 `/Library/Audio/Plug-Ins/...`，需要 sudo。

### 3.4 验证 AU

```bash
auval -v aufx Ssax Imsm
```

`aufx` = effect，`Ssax` = `PLUGIN_CODE`，`Imsm` = `PLUGIN_MANUFACTURER_CODE`。最后一行出现 `AU VALIDATION SUCCEEDED` 才算 AU 真的合规（Logic 就是用这套校验决定是否显示插件）。列全部已注册 AU：`auval -a | grep -i immersivessa`。

### 3.5 在宿主里确认

- **Reaper**：Preferences → Plug-ins → VST → Re-scan；AU 在 `AU` 分类下。轨道设 12 声道，插 7.1.4 素材，看是否识别成 7.1.4 而不是 5.1。
- **Logic Pro**：首次启动会跑插件管理器，若被拒，先看 `auval` 输出；必要时在插件管理器里 Reset & Rescan。
- **Live / Studio One**：AU 与 VST3 都可，务必用 12 声道轨道测 7.1.4。

---

## 四、签名与公证（只在对外分发时需要）

自己机器上用，unsigned 也能加载；从网上下载的包里带 quarantine 位，先清掉：

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/ImmersiveSSA.vst3
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/ImmersiveSSA.component
```

对外分发则要 Developer ID Application 证书（Apple Developer Program，99 USD/年）：

```bash
# 1) 签名（脚本里已封装，--options runtime 打开 hardened runtime）
CODESIGN_ID="Developer ID Application: Your Name (TEAMID)" ./scripts/build-macos.sh

# 2) 打包
ditto -c -k --keepParent src/build-macos/plugin/ImmersiveSSA_artefacts/Release/VST3/ImmersiveSSA.vst3 ISA-vst3.zip
ditto -c -k --keepParent src/build-macos/plugin/ImmersiveSSA_artefacts/Release/AU/ImmersiveSSA.component ISA-au.zip

# 3) 公证（需要 app-specific password 或 API key）
xcrun notarytool submit ISA-vst3.zip --apple-id you@example.com --team-id TEAMID --password "app-specific-pw" --wait
xcrun notarytool submit ISA-au.zip    --apple-id you@example.com --team-id TEAMID --password "app-specific-pw" --wait

# 4) 装订票据
xcrun stapler staple ~/Library/Audio/Plug-Ins/VST3/ImmersiveSSA.vst3
xcrun stapler staple ~/Library/Audio/Plug-Ins/Components/ImmersiveSSA.component
```

注意：公证是对 zip 做的，装订要在解包后的 bundle 上做；`--deep` 只用于签名，验证用 `codesign --verify --deep --strict -vv`。

---

## 五、用 GitHub Actions 出包（没有 Mac 在手上时）

`.github/workflows/macos-build.yml`：推 `main`（改动 `src/**`、`scripts/**` 或工作流本身）或手动 Run workflow，runner 是 `macos-latest`，产出工件 `ImmersiveSSA-macos-universal`，内含三个 zip（vst3 / au / standalone）。

最近一次成功的运行：[run 48955153863](https://github.com/yuanxuecheng/ISSA/actions/runs/48955153863)，在页面底部的 **Artifacts** 里下载（需登录）。

下载后：

```bash
unzip ImmersiveSSA-au-macos.zip -d ~/Downloads
cp -R ~/Downloads/ImmersiveSSA.component ~/Library/Audio/Plug-Ins/Components/
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/ImmersiveSSA.component
auval -v aufx Ssax Imsm
```

CI 里的产物是 **unsigned**，只适合自己测；对外分发仍走第四节的签名 + 公证。

---

## 六、已验证 / 还没验证（如实分开）

**CI 已验证（run `48955153863`，macOS runner，AppleClang 21 / CMake 4.5.1）**

- CMake 配置成功（Ninja + 通用二元 + 部署目标 11.0）。
- `ImmersiveSSA_VST3` / `_AU` / `_Standalone` 三个目标在 clang 下编译链接通过（`-Wall -Wextra -Wpedantic` 未中断构建）。
- `ssa_tests` 在 macOS 上 171 项断言全绿。
- `auval -v aufx Ssax Imsm` 报 **AU VALIDATION SUCCEEDED**，CI 已把它设成硬门禁（不是"跑了就算过"）。
- 工件 `ImmersiveSSA-macos-universal` 上传成功，内含 vst3 / au / standalone 三个 zip。

**顺带修掉的两个真问题**（都是 CI 才暴露的）

1. `runs-on: macos-14` 在这个账号上被解析成未启用的 runner 配置，作业 1 秒内取消：`The configuration 'macos-14-arm64-us-default' is not supported`。改用 `macos-latest` 后正常。
2. 顶层 `project(... LANGUAGES CXX)` 与 JUCE 自己的 `LANGUAGES C CXX` 冲突：Ninja + CMake 4.5 在 generate 阶段直接失败，报 `Missing variable is: CMAKE_C_COMPILE_OBJECT`。顶层加上 C 语言后解决（Windows/VS 一直没暴露这个差异）。

**还没验证**

1. 装进宿主实测：Logic / Reaper 加载、12 声道总线是否识别成 7.1.4、读数与 Windows 是否一致。
2. PingFang SC 比 YaHei UI 略宽，面板上的中文标题与读数标签可能需要 1–2 px 字号微调。
3. Standalone 首次选输入设备会弹麦克风权限（不开输入则不影响）。
4. 签名与公证链路（第四节）只在文档层面写好，没有实际签过。

---

## 七、排错

| 现象 | 原因 | 处理 |
|---|---|---|
| `auval` 找不到 AU | 没装到 `~/Library/Audio/Plug-Ins/Components`，或系统缓存 | 手动拷贝后 `killall -9 AudioComponentRegistrar`，再 `auval -a` |
| Logic 里看不到插件 | AU 校验未通过 | 先跑 `auval -v aufx Ssax Imsm`，按报错改 |
| 双击 .app 提示"无法打开" | 未签名 + quarantine | `xattr -dr com.apple.quarantine <bundle>`；或右键 → 打开 |
| Reaper 里 7.1.4 显示成 5.1 | 轨道声道数不是 12 | 轨道 I/O 设 12 channels，或切开 12 路离散总线 |
| 中文变成方框 | 字体名在系统里不存在 | 确认 `UiFonts.h` 的 macOS 分支是 `PingFang SC`；可用"字体册"核对 |
| `lipo -archs` 只出一个架构 | 配置时 `CMAKE_OSX_ARCHITECTURES` 被缓存成旧值 | `rm -rf src/build-macos` 重新配置 |
