# 编译环境部署（索引页）

> 本文件原为一段聊天回复的粘贴，内容已被正式文档取代。请直接看：

**[Immersive_SSA_Compile_Environment_Deploy_Guide_v1.0.md](./Immersive_SSA_Compile_Environment_Deploy_Guide_v1.0.md)**（版本 v1.1，含 JUCE 依赖、CMake 版本坑、三个构建目标与产物路径）

最短路径（Windows，已实测）：

```powershell
git clone --depth 1 --branch 8.0.12 https://github.com/juce-framework/JUCE third_party/JUCE
$cm = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
& $cm -S src -B src/build
& $cm --build src/build --target ssa_tests --config Debug
& src\build\tests\Debug\ssa_tests.exe
```
