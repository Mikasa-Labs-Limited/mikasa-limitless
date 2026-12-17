# Mikasa Labs | LIMITLESS
*Technology Without Limits*

A blue/silver neon arcade shooter in C++17 + raylib.

## Prerequisites (Windows)
1. VS Code + extensions: **C/C++** and **CMake Tools**
2. A compiler: **MSYS2 MinGW-w64** (`pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja`) or Visual Studio Build Tools
3. Internet on first build (CMake downloads raylib)

## Run
Open this folder in VS Code, then:
- `Ctrl+Shift+B` to build, or `F5` to build and launch
- Terminal alternative: `cmake -S . -B build -G "MinGW Makefiles" && cmake --build build && build\MikasaLimitless.exe`

## Controls
WASD / Arrows move | SPACE fire | P pause | ESC quit

Collect the **M** orbs for 8 seconds of LIMITLESS mode (triple shot, rapid fire).
# LIMITLESS

A fast arcade space shooter built with C++ and raylib, by Mikasa Labs Limited.

Move: WASD / Arrows | Fire: Space | Pause: P
