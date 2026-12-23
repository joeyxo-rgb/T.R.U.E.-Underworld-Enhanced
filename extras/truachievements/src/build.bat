@echo off
rem Builds TruAchievements.asi (32-bit x86 DLL) with bundled ImGui 1.91.5 and miniz tinfl.
rem Relative to this script; outputs go to build\extras\truachievements (not committed).
setlocal
set "SRC=%~dp0"
for %%I in ("%SRC%..\..\..") do set "ROOT=%%~fI"
set "IMGUI=%SRC%third_party\imgui"
set "MINIZ=%SRC%third_party\miniz"
set "OUT=%ROOT%\build\extras\truachievements"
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
cl /nologo /LD /O2 /MT /W4 /WX /std:c++17 /D_CRT_SECURE_NO_WARNINGS /I"%SRC%." /I"%MINIZ%" /I"%IMGUI%" /I"%IMGUI%\backends" /Fo"%OUT%\TruAchievements.obj" /Fe"%OUT%\TruAchievements.asi" "%SRC%TruAchievements.cpp" "%OBJ%\miniz_tinfl.obj" "%OBJ%\imgui.obj" "%OBJ%\imgui_draw.obj" "%OBJ%\imgui_tables.obj" "%OBJ%\imgui_widgets.obj" "%OBJ%\imgui_impl_dx9.obj" "%OBJ%\imgui_impl_win32.obj" /link /NOLOGO kernel32.lib user32.lib gdi32.lib || exit /b 1
del "%OUT%\TruAchievements.obj" "%OUT%\TruAchievements.exp" "%OUT%\TruAchievements.lib" 2>nul
copy /y "%SRC%TruAchievements.ini" "%OUT%\TruAchievements.ini" >nul
echo built %OUT%\TruAchievements.asi
