@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
"C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" "D:\My Documents\My development\ImmersiveSSA\src\build\ImmersiveSSA.slnx" /p:Configuration=Debug /p:Platform=x64 /t:ImmersiveSSA_Standalone /m
exit /b %ERRORLEVEL%
