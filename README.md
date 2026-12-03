# ReResoddedFramework

Remake of [ResoddedFramework](https://github.com/Electr0Gunner/ResoddedFramework) optimized for more performance and ease of use.
Also maked easly to extend with new content and easly to spot a bugs.

## Features

- Harderned codebase to prevent bad modding practices.
- Removed legacy code.
- Easy to extend with new content.
- Widescreen support.

## Build and run

Install Git, Git LFS, CMake 3.28 or newer, Ninja, and a C++23 toolchain. Set up and
bootstrap vcpkg before running CMake. The configure step installs the dependencies
from `vcpkg.json`. [vcpkg setup guide](https://learn.microsoft.com/en-us/vcpkg/get_started/get-started)

Run these commands from the repository root to fetch the game assets.

```sh
git lfs install
git lfs pull
```

### Linux (x64)

Use a compiler and standard library that support C++23 features such as `<print>`
and `std::ranges::contains`. Install the usual vcpkg build tools, including
`curl`, `tar`, `zip`, `unzip`, and `pkg-config`. If vcpkg reports missing
system development packages, install the packages listed in its error.
[vcpkg Linux prerequisites](https://learn.microsoft.com/en-us/vcpkg/concepts/supported-hosts)

Set `VCPKG_ROOT` to your vcpkg checkout, then configure and build.

```sh
export VCPKG_ROOT="/path/to/vcpkg"
cmake --preset linux-x64-debug
cmake --build --preset linux-x64-debug
(cd Export && ./LawnProject)
```

For a release build, use `linux-x64-release` in both CMake commands.

### Windows (MSVC)

Install Visual Studio or Build Tools with the **Desktop development with C++**
workload. Open the **x64 Native Tools Command Prompt** and change to the
repository root. [MSVC command-line setup](https://learn.microsoft.com/en-us/cpp/build/building-on-the-command-line)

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

Debug and release builds write the executable to `Export/` and copy the contents
of `assets/` alongside it.

## C++ checks

Project C++ headers use `.hpp`. Use these targets with a configured build preset.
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

# Credits

### Special Thanks

- [Electr0Gunner](https://github.com/Electr0Gunner) -> Creator of original ResoddedFramework

### Acknowledgements
- PopCap -> Franchise and Open-Source Engine
- Teams behind SDL, Freetype, BASS, and other dependencies.
