@echo off
rem Builds audio_test.exe into the folder given as the first argument.
setlocal
if "%~1"=="" (echo usage: build.cmd output-folder & exit /b 1)
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist "%~1" mkdir "%~1"
set CORE=%~dp0..\..\Source\TSDRally\Rally
cl /nologo /std:c++20 /O2 /MD /EHsc /GR- /W4 /WX /I "%CORE%\Public" /Fo"%~1\\" /Fe"%~1\audio_test.exe" "%~dp0audio_test.cpp" "%CORE%\Private\Audio.cpp" "%CORE%\Private\Radio.cpp" "%CORE%\Private\CoDriver.cpp"
