# _yabge_ 
_Yet Another Boooooooring Game Engine..._

Overview
--------
A ECS architectured engine written in C using SDL3. Currently under development, and created not for the purpose of making a game but for funzies.

Status
------
Currently working, very slow though only 1000 FPS on a dumb and simple Flappy Bird clone (which is abismal because games like Quake could probably run at 1000 FPS aswell).


# Build

How to build the damn thing? Using `CMake`, because it works (no other reason).

Windows
-------
Due to `MSVC cl` not supporting a plethera of features I require (as always), you can't use it for now. Maybe in the future (joke lmao).

Currently supported (that I've tested) compilers:
- `MSYS2 clang`

Compilers that I haven't used but see no reason as to why they couldn't be used:
- `MSVC clang-cl` (ok i lied i see a few reasons)
- `MSYS2/MINGW64 gcc`

You will also need a valid C++ compiler like `clang++` to compile SDL3 and its subsidiaries. And make sure you use the compilers of the same toolchain (`clang` and `clang++`)

One more requirement is that `Ninja` is installed.

Once you have installed them, open a terminal inside the directory of _yabge_ and run the following command:
```powershell
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=<insert c compiler here> -DCMAKE_CXX_COMPILER=<insert c++ compiler here>
```

If you don't for some reason have your compilers available via. the Path enviorment variable. Plop the full path to your C and C++ compilers instead.

And then proceed to build it (proceed? SAY IT! PROCEED PROCEED PROCEED)

```powershell
cmake --build build --parallel 8
```

Linux
-----
To whomever read thee, you probably have a brain. A functional one at that. Read the prior documentation for building on Windows and use your imagination.