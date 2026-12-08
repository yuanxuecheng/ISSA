@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 > "D:\My Documents\家庭\我的开发\ImmersiveSSA\cmake_log.txt" 2>&1
cd /d "D:\My Documents\家庭\我的开发\ImmersiveSSA\src\build"
"C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" .. -G "Visual Studio 18 2026" -A x64 >> "D:\My Documents\家庭\我的开发\ImmersiveSSA\cmake_log.txt" 2>&1
echo CMAKE_EXIT_CODE=%ERRORLEVEL% >> "D:\My Documents\家庭\我的开发\ImmersiveSSA\cmake_log.txt"
