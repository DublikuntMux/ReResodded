# ReResodded

Mod based on [ResoddedFramework](https://github.com/Electr0Gunner/ResoddedFramework) optimized for more performance and ease of use.
Also maked easly to extend with new content and easly to spot a bugs.

## Features

- Harderned codebase to prevent bad modding practices.
- Removed legacy code.
- Widescreen support.
- Gameplay changes (see [DIFFERENCE.md](DIFFERENCE.md))

## Build and run

Install Git, Git LFS, CMake or newer, Ninja, and a C++23 toolchain. Set up and
bootstrap vcpkg before running CMake. The configure step installs the dependencies
from `vcpkg.json`. [vcpkg setup guide](https://learn.microsoft.com/en-us/vcpkg/get_started/get-started)

Run these commands from the repository root to fetch the game assets.

```sh
git lfs install
git lfs pull
```

### Linux

```sh
export VCPKG_ROOT="/path/to/vcpkg"
cmake --preset linux-x64-debug
cmake --build --preset linux-x64-debug
cd Export
./LawnProject
```

For a release build, use `linux-x64-release` in both CMake commands.

### Windows

```bat
set "VCPKG_ROOT=C:\path\to\vcpkg"
cmake --preset windows-x64-debug-msvc
cmake --build --preset windows-x64-debug
cd Export
LawnProject.exe
```

For a release build, replace `debug` with `release` in both preset names.
For a 32-bit build, use the **x64_x86 Cross Tools Command Prompt** and replace
`x64` with `x86` in both preset names.

## C++ checks

The format targets require clang-format 21 or newer. The tidy target uses clang-tidy
and run-clang-tidy.

```sh
cmake --build --preset linux-x64-debug --target format-check
cmake --build --preset linux-x64-debug --target format
cmake --build --preset linux-x64-debug --target tidy
```

`format` applies `.clang-format` to every `.cpp` and `.hpp` under `src/`.
`format-check` reports files that need formatting.
`tidy` reports C++ diagnostics, including missing and unused includes, for the
translation units in the selected build.

Register the pre-commit hook once per clone using Git 2.54 or newer. It checks
staged C++ contents with clang-format and runs alongside the Git LFS hooks.
Set `CLANG_FORMAT` if your executable has a versioned name.

```sh
git config --local hook.reresodded-format.event pre-commit
git config --local hook.reresodded-format.command ./.githooks/pre-commit
```

# Credits

### Special Thanks

- [Electr0Gunner](https://github.com/Electr0Gunner) -> Creator of original ResoddedFramework

### Acknowledgements
- PopCap -> Franchise and Open-Source Engine
- Teams behind SDL, Freetype, BASS, and other dependencies.
