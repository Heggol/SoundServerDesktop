@echo off

echo Setting up git submodules...
git submodule update --init --recursive

echo Generating Visual Studio project files and compile commands...
vendor\premake\premake5.exe ecc
vendor\premake\premake5.exe vs2022 

if %errorlevel% neq 0 (
    echo Failed to generate project files
    pause
    exit /b %errorlevel%
)

echo Project files generated successfully!
msbuild SoundServerDesktop.sln /p:Configuration=Debug /p:Platform=x64
echo Use `msbuild SoundServerDesktop.sln /p:Configuration=Release /p:Platform=x64` to run the release build, the debug build was built automatically (make sure you have some version of Visual Studio 2022 installed).
pause