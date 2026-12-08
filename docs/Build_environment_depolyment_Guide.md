我来帮你整理本地编译环境的部署指南。
编译环境部署指南已保存，你可以在这里下载：

[Immersive_SSA_Compile_Environment_Deploy_Guide_v1.0.md](sandbox:///mnt/agents/output/Immersive_SSA_Compile_Environment_Deploy_Guide_v1.0.md)

---

核心要点速览：

你只需要两样东西：CMake + C++ 编译器。Phase 1 代码是纯 C++17，零外部依赖，不需要装任何第三方库。

Windows 最简路径：
1. 下载 [Visual Studio Community 2022](https://visualstudio.microsoft.com/zh-hans/downloads/)（社区版，个人免费）
2. 安装时勾选 "使用 C++ 的桌面开发" + MSVC v143 + Windows SDK
3. 从开始菜单打开 "Developer Command Prompt for VS 2022"
4. 执行 `cd src && mkdir build && cd build && cmake .. && cmake --build . && ctest --output-on-failure`

不想装完整 IDE？ 用 [MSVC Build Tools](https://visualstudio.microsoft.com/zh-hans/downloads/)（页面下拉找到 "Tools for Visual Studio"），只装命令行工具，体积小很多。

偏好开源工具链？ 用 [MSYS2](https://www.msys2.org/) 装 MinGW-w64，一条命令 `pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain` 搞定 gcc/g++/cmake。

macOS 就两行：`xcode-select --install` + `brew install cmake`。

Linux 就一行：`sudo apt install build-essential cmake`。

编译成功后的产物在 `build/` 目录下，有任何报错直接把终端日志贴给我。