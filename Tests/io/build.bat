@echo off
rem Builds io_test. usage: build.bat <output folder>
if "%~1"=="" exit /b 2
set SRC=%~dp0..\..\Source\TSDRally\Rally
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
pushd "%~1"
rem The core is compiled without exceptions and RTTI, as Unreal does.
cl /nologo /std:c++20 /O2 /W4 /WX /permissive- /EHs-c- /GR- /D_HAS_EXCEPTIONS=0 /utf-8 /c /I "%SRC%\Public" "%SRC%\Private\Settings.cpp" "%SRC%\Private\Telemetry.cpp" "%SRC%\Private\Input.cpp" || (popd & exit /b 1)
cl /nologo /std:c++20 /O2 /W4 /WX /permissive- /EHsc /D_HAS_EXCEPTIONS=0 /utf-8 /I "%SRC%\Public" "%~dp0io_test.cpp" Settings.obj Telemetry.obj Input.obj user32.lib /Fe:io_test.exe || (popd & exit /b 1)
popd
