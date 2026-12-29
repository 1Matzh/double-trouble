@echo off
rem Double Trouble
rem Copyright (c) 2026 1Matzh. All rights reserved.
rem Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
rem See LICENSE in the repository or the release package for the full terms.

setlocal
if not defined VSINSTALLDIR (
  for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "DT_VS=%%v"
)
if defined DT_VS call "%DT_VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist dist mkdir dist
cl /nologo /std:c++20 /EHsc /W4 /O2 /MT tests\pose_test.cpp /Fo.dev\dt_test.obj /Fe.dev\dt_test.exe || exit /b 1
.dev\dt_test.exe || exit /b 1
cl /nologo /std:c++20 /EHsc /W4 /O2 /MT /I.dev\VISE-HEAD\sdk\include /LD native\plugin.cpp /Fo.dev\dt_plugin.obj /link /OUT:dist\double_trouble_pose.asi /IMPLIB:.dev\dt_plugin.lib user32.lib || exit /b 1
