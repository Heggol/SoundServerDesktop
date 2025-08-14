#!/bin/bash

set -x
set -e

echo "Setting up git submodules..."
git submodule update --init --recursive

echo "Generating makefiles and compile commands..."
vendor\premake\premake5.exe ecc
./vendor/premake/premake5 gmake2

if [ $? -ne 0 ]; then
    echo "Failed to generate makefiles"
    exit 1
fi

echo "Project files generated successfully!"
make config=debug


if [ $? -ne 0 ]; then
    echo "Build failed"
    exit 1
fi

echo "Use `make config=release` to run the release build, the debug build was built automatically"
echo "Build completed successfully!"