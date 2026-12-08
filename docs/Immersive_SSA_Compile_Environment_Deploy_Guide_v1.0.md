# Immersive SSA 编译环境部署指南

> **版本**: v1.1（文件名沿用 v1.0，内容已更新）  
> **日期**: 2026-12-08  
> **适用**: Windows 10/11 x64（**已在 VS 2026 + MSVC 14.51 实测**）；macOS / Linux 未实测，见第六节  
> **范围**: DSP 内核单测 + VST3 插件 + Standalone

---

## 一、依赖清单

| 组件 | 版本（实测） | 说明 |
|------|--------------|------|
| Visual Studio | 2026 Community，MSVC 14.51.36231，Windows SDK 10.0.26100 | 需勾选「使用 C++ 的桌面开发」 |
| CMake | **4.3.1-msvc1（VS 自带）** | 关键，见第三节 |
| JUCE | 8.0.12 | 需手动克隆到 `third_party/JUCE`，不入库 |
| Git | 2.54+ | 拉 JUCE、版本管理 |

> DSP 内核（`ssa_dsp`）本身仍然零外部依赖；但 **插件目标必须要有 JUCE**，`src/plugin/CMakeLists.txt` 找不到会直接 `FATAL_ERROR` 退出。

---

## 二、一次性准备

```powershell
# 1) 克隆仓库（JUCE 不在仓库里）
git clone <repo-url> ImmersiveSSA
cd ImmersiveSSA

# 2) 拉 JUCE 8.0.12 到 third_party/JUCE
git clone --depth 1 --branch 8.0.12 https://github.com/juce-framework/JUCE third_party/JUCE

# 3) 确认路径
Test-Path third_party/JUCE/CMakeLists.txt   # 必须是 True
```

目录约定：`src/` 是 CMake 源目录（`CMakeLists.txt` 在 `src/` 下），不是仓库根目录。

---

## 三、构建（务必用 VS 自带的 CMake）

```powershell
$cm = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

# 仅首次：配置
& $cm -S src -B src/build

# 单元测试（最快，改 DSP 时用这个）
& $cm --build src/build --target ssa_tests --config Debug
& src\build\tests\Debug\ssa_tests.exe

# VST3（构建后自动安装到公共 VST3 目录）
& $cm --build src/build --target ImmersiveSSA_VST3 --config Debug

# Standalone（不装宿主也能看界面）
& $cm --build src/build --target ImmersiveSSA_Standalone --config Debug
```

> **为什么不能用 PATH 上的 cmake**：构建目录由 VS 自带 CMake 4.3.x 生成，缓存里记着 `CMAKE_ROOT=...\CMake\share\cmake-4.3`。若用 4.4.x 触发重配，模块会混用，直接报：
>
> ```
> CMake Error at .../CMakeCompilerIdDetection.cmake:126 (message):
>   No preprocessor test for "PellesC"
> ```
>
> 症状是配置阶段就失败，不是代码问题。要么固定用上面那条全路径，要么整个删掉 `src/build` 用同一套 CMake 重新生成。

### 产物位置

| 产物 | 路径 |
|------|------|
| 单测可执行 | `src\build\tests\Debug\ssa_tests.exe` |
| VST3（构建目录内） | `src\build\plugin\ImmersiveSSA_artefacts\Debug\VST3\ImmersiveSSA.vst3` |
| VST3（已安装） | `C:\Program Files\Common Files\VST3\ImmersiveSSA.vst3` |
| Standalone | `src\build\plugin\ImmersiveSSA_artefacts\Debug\Standalone\ImmersiveSSA.exe` |
| DSP 静态库 | `src\build\dsp\Debug\ssa_dsp.lib` |

安装到 `C:\Program Files\Common Files\VST3` 需要写权限；若安装失败，多半是权限，不是编译错误。

---

## 四、工程约定

- C++17，`/W4 /WX- /utf-8`（源码含中文注释与字符串，**必须保留 `/utf-8`**，否则 MSVC 会按 GBK 解码出乱码）
- `ssa_dsp` 不得 `#include` 任何 JUCE 头；只有 `src/plugin` 链接 JUCE
- 新增 DSP 源文件要同步改 `src/dsp/CMakeLists.txt`；新增测试要同步改 `src/tests/CMakeLists.txt` 并在 `test_main.cpp` 的 `runAllTests()` 里挂上（**踩过坑**：`test_meter.cpp` 曾写好但没挂，白跑三个月）

---

## 五、常见问题

| 现象 | 原因 | 处理 |
|------|------|------|
| `No preprocessor test for "PellesC"` | CMake 版本混用 | 用 VS 自带 cmake 全路径，或删 `src/build` 重配 |
| `JUCE not found at .../third_party/JUCE` | JUCE 没拉 | 按第二节克隆 8.0.12 |
| `cl 不是内部命令` | 没进 VS 开发者环境 | 用 VS 自带 cmake（它会自己找工具链），或先跑 `vcvars64.bat` |
| 中文变乱码 | 缺 `/utf-8` | 检查根 `CMakeLists.txt` 的 `add_compile_options` |
| `ssa_tests` 找不到测试 | 测试没挂进 `runAllTests()` | 见第四节 |
| VST3 装不进 Program Files | 无写权限 | 用管理员终端构建，或手工复制 .vst3 |
| 改完 CMakeLists 编译没反应 | VS 生成器未重配 | 删 `src/build/ZERO_CHECK` 或重新 `-S -B` 配置 |

---

## 六、macOS / Linux

DSP 内核与单测在这两个平台应当可直接构建（零外部依赖）：

```bash
# macOS
xcode-select --install
brew install cmake
cmake -S src -B src/build && cmake --build src/build --target ssa_tests

# Ubuntu/Debian
sudo apt install build-essential cmake
cmake -S src -B src/build && cmake --build src/build --target ssa_tests
```

**但整体配置尚未在此二平台实测**：`src/CMakeLists.txt` 默认包含 `plugin` 子目录，而 JUCE 的 macOS/Windows 差异（AU 目标、bundle 布局）没验证过。目前只在 Windows 出过 VST3 与 Standalone 的成功产物，macOS 上若只跑 DSP，建议临时注释掉 `add_subdirectory(plugin)`。

---

## 七、当前产物状态

- `ssa_tests`：150 项断言全绿
- `ImmersiveSSA_VST3`（Debug）：可编译、可安装、可被扫描
- `ImmersiveSSA_Standalone`（Debug）：可启动常驻
- Release 配置未系统验证（仓库里只有 7 月留下的一次旧 Release 产物；JUCE 目标默认开 LTO，编译时间会明显变长）
