@echo off
setlocal
if not defined VSINSTALLDIR (
  for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "DT_VS=%%v"
)
if defined DT_VS call "%DT_VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /O2 /MT tools\mirror_clips.cpp /Fo.dev\mirror_clips.obj /Fe.dev\mirror_clips.exe || exit /b 1
.dev\mirror_clips.exe


