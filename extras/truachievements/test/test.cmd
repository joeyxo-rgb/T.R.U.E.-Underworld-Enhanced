@echo off
rem Builds and runs the offline logic tests for TruAchievements (relative paths).
rem Outputs go to build\extras\truachievements\test (not committed).
setlocal
set "TEST=%~dp0"
for %%I in ("%TEST%..\..\..") do set "ROOT=%%~fI"
set "SRC=%TEST%..\src"
set "IMGUI=%SRC%\third_party\imgui"
set "MINIZ=%SRC%\third_party\miniz"
set "OUT=%ROOT%\build\extras\truachievements\test"
set "OBJ=%OUT%\obj"
set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%VCVARS%" (
    echo Visual Studio 2022 Build Tools not found: "%VCVARS%"
    exit /b 1
)
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%OBJ%" mkdir "%OBJ%"
call "%VCVARS%" amd64_x86 >nul || exit /b 1
cl /nologo /c /O2 /MT /W3 /std:c++17 /D_CRT_SECURE_NO_WARNINGS /I"%MINIZ%" /I"%IMGUI%" /I"%IMGUI%\backends" /Fo"%OBJ%\\" "%MINIZ%\miniz_tinfl.c" "%IMGUI%\imgui.cpp" "%IMGUI%\imgui_draw.cpp" "%IMGUI%\imgui_tables.cpp" "%IMGUI%\imgui_widgets.cpp" "%IMGUI%\backends\imgui_impl_dx9.cpp" "%IMGUI%\backends\imgui_impl_win32.cpp" || exit /b 1
cl /nologo /O2 /MT /W3 /std:c++17 /D_CRT_SECURE_NO_WARNINGS /I"%SRC%" /I"%MINIZ%" /I"%IMGUI%" /I"%IMGUI%\backends" /Fo"%OUT%\TruAchievements_logic.obj" /Fe"%OUT%\TruAchievements_logic.exe" "%TEST%TruAchievements_logic.cpp" "%OBJ%\miniz_tinfl.obj" "%OBJ%\imgui.obj" "%OBJ%\imgui_draw.obj" "%OBJ%\imgui_tables.obj" "%OBJ%\imgui_widgets.obj" "%OBJ%\imgui_impl_dx9.obj" "%OBJ%\imgui_impl_win32.obj" /link /NOLOGO kernel32.lib user32.lib gdi32.lib || exit /b 1
pushd "%OUT%"
"%OUT%\TruAchievements_logic.exe"
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
