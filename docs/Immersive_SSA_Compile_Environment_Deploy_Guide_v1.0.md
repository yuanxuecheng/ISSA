# Immersive SSA Phase 1 编译环境部署指南

> **版本**: v1.0  
> **日期**: 2026-05-15  
> **适用平台**: Windows / macOS / Linux  
> **目标**: 在本地环境编译 Phase 1 DSP Core 并运行单元测试

---

## 一、你需要什么

Kimi Code 生成的 Phase 1 代码是纯 C++17，零外部依赖。你只需要两样东西：

1. **CMake** (构建系统，生成编译指令)
2. **C++ 编译器** (把代码变成可执行文件)

---

## 二、Windows 部署方案 (推荐 MSVC)

### 方案 A：Visual Studio 2022 (最推荐，功能最全)

**下载地址**：https://visualstudio.microsoft.com/zh-hans/downloads/

**安装步骤**：

1. 下载 **"Visual Studio Community 2022"** (社区版，个人免费)
2. 运行安装器，勾选 **"使用 C++ 的桌面开发"** 工作负载
3. 在右侧 **"安装详细信息"** 中确保勾选：
   - **MSVC v143 - VS 2022 C++ x64/x86 生成工具**
   - **Windows 11 SDK** (或 Windows 10 SDK，根据你的系统)
   - **C++ CMake工具** (可选但建议勾选)
4. 点击安装，等待完成 (约 5-15GB，根据网络情况 10-30 分钟)

**验证安装**：
```cmd
# 打开 "Developer Command Prompt for VS 2022" (开始菜单搜索)
cmake --version
cl
```
看到版本号即成功。

---

### 方案 B：MSVC Build Tools (轻量，仅命令行)

如果你不想装完整的 Visual Studio IDE，只装编译工具：

**下载地址**：https://visualstudio.microsoft.com/zh-hans/downloads/  
→ 页面下拉找到 **"Tools for Visual Studio"** → **"Build Tools for Visual Studio 2022"**

**安装步骤**：

1. 下载 `vs_BuildTools.exe`
2. 勾选 **"C++ build tools"** 工作负载
3. 确保勾选：
   - **MSVC v143 - VS 2022 C++ x64/x86 build tools**
   - **Windows 10/11 SDK**
4. 安装完成后，从开始菜单打开 **"Developer Command Prompt for VS 2022"**

---

### 方案 C：MinGW-w64 (开源替代)

如果你偏好开源工具链，或需要跨平台一致性：

**推荐通过 MSYS2 安装** (最稳定、最新)：

1. **下载 MSYS2**：https://www.msys2.org/ → 下载 `msys2-x86_64-latest.exe`
2. **安装**：一路默认，建议路径 `C:\msys64`
3. **更新系统包**：打开 MSYS2 UCRT64 终端，执行：
   ```bash
   pacman -Syu
   # 如果提示关闭窗口，关闭后重新打开，再执行一次
   pacman -Syu
   ```
4. **安装工具链**：
   ```bash
   pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain
   ```
   提示选择时直接按 Enter (全选)，确认安装输入 `Y`
5. **添加环境变量**：把 `C:\msys64\ucrt64\bin` 加到系统 PATH
6. **验证**：
   ```cmd
   gcc --version
   g++ --version
   cmake --version
   ```

> 注：MinGW 与 MSVC 生成的二进制不兼容，建议统一用一种。

---

## 三、macOS 部署方案

### 方案 A：Xcode Command Line Tools (推荐)

```bash
# 在终端执行，自动安装
xcode-select --install

# 安装 CMake
brew install cmake

# 验证
clang --version
cmake --version
```

如果没有 Homebrew，先安装：
```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

---

### 方案 B：从官网下载 CMake

https://cmake.org/download/ → 下载 macOS `.dmg` 安装包

---

## 四、Linux 部署方案 (Ubuntu/Debian)

```bash
# 更新包列表
sudo apt update

# 安装编译工具链 + CMake
sudo apt install build-essential cmake

# 验证
gcc --version
g++ --version
cmake --version
```

---

## 五、编译 Phase 1 项目

环境就绪后，在项目根目录执行：

```bash
# 进入代码目录
cd src

# 创建编译目录
mkdir build && cd build

# 生成编译文件
cmake ..

# 编译
cmake --build .

# 运行测试
ctest --output-on-failure
```

---

## 六、常见问题速查

| 问题 | 原因 | 解决 |
|------|------|------|
| `cmake 不是内部命令` | 没加 PATH | Windows 安装时勾选 "Add to PATH"，或手动添加 |
| `cl 不是内部命令` | 没开 Developer Prompt | 从开始菜单打开 "Developer Command Prompt for VS 2022" |
| `No C++ compiler found` | 没装编译器 | 重新运行安装器，勾选 C++ 工作负载 |
| `CMake 版本过低` | 需要 3.15+ | 官网下载最新版覆盖安装 |
| `ctest 找不到测试` | 编译失败 | 检查 `cmake --build .` 是否有错误 |

---

## 七、推荐配置 (按优先级)

| 场景 | 推荐方案 | 理由 |
|------|----------|------|
| 主力开发 Windows | Visual Studio Community 2022 | IDE 调试方便，CMake 原生支持 |
| 轻量/CI 环境 Windows | MSVC Build Tools | 体积小，命令行干净 |
| 跨平台一致性 | MSYS2 + MinGW-w64 | GCC 全平台行为一致 |
| macOS | Xcode CLI + Homebrew | 原生工具链，无兼容问题 |
| Linux | apt install build-essential | 一行命令搞定 |

---

## 八、下一步

编译成功后，你会在 `build/` 目录下看到可执行文件和测试报告。有任何编译错误或测试失败，直接把终端输出的日志贴给我，我来修复。
