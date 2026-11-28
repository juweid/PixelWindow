# PixelWindow

A lightweight cross-platform C++ library providing an OpenGL window for drawing individual pixels to a canvas.

## Requirements

- CMake >= 3.21
- A C++17 compiler (MSVC, GCC, or Clang)
- OpenGL development libraries (and X11/Wayland dev packages for GLFW on Linux)
- Git (for CMake `FetchContent` to download GLFW and Glad at configure time)

## Building

Dependencies (`glfw` and `glad`) are fetched automatically via CMake `FetchContent`.

### Using CMake Presets

List available presets for your platform:

```bash
cmake --list-presets
```

Configure and build (example for Linux, macOS, or Windows):

```bash
# Linux
cmake --preset linux-debug
cmake --build --preset linux-debug

# macOS
cmake --preset macos-debug
cmake --build --preset macos-debug

# Windows (Ninja, from a Visual Studio Developer Prompt, IDE, or MinGW)
cmake --preset windows-debug
cmake --build --preset windows-debug
```

### Without Presets

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Using in Another CMake Project

```cmake
include(FetchContent)

FetchContent_Declare(
    PixelWindow
    GIT_REPOSITORY https://github.com/juweid/PixelWindow.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(PixelWindow)

target_link_libraries(my_app PRIVATE PixelWindow::PixelWindow)
```

Building the example executable is automatically disabled when PixelWindow is included as a subproject. You can override this with `-DPIXELWINDOW_BUILD_EXAMPLES=ON`.
