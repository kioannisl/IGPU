# WMuehle

C++20 executable using [Dawn](https://dawn.googlesource.com/dawn) (Google's WebGPU implementation), with Catch2 tests.

## Layout

```
CMakeLists.txt        generated with gen_cmake.py
CMakePresets.json     x64-* presets (Windows / Visual Studio), unix-* presets (Linux / macOS)
src/main.cpp          creates a GpuContext and prints the adapter
src/gpu_context.*     Dawn instance + adapter + device wrapper
tests/                Catch2 tests (built from src/ without main.cpp)
```

## Requirements

- CMake 3.22 or newer, Ninja, a C++20 compiler (MSVC 2022, GCC 11+, Clang 14+)
- **git and Python 3** on the PATH. Dawn's CMake runs a Python script that downloads its own dependencies.
- Internet access on the first configure. The first build takes a long time, because Dawn is compiled from source.

## Build and run

Windows (Developer PowerShell) or Visual Studio "Open Folder": pick `x64-debug`.

```
cmake --preset x64-debug
cmake --build --preset x64-debug
ctest --preset x64-debug
.\out\build\x64-debug\WMuehle.exe
```

Linux / macOS:

```
cmake --preset unix-debug
cmake --build --preset unix-debug
ctest --preset unix-debug
```

(Replace `debug` with `release`, `relwithdebinfo` or `asan`.)

## Tests

`tests/test_gpu_context.cpp`: one test needs no GPU, one creates a Dawn instance, and one creates a full device.
The device test is **skipped** (not failed) when the machine has no usable WebGPU adapter.

## Regenerating CMakeLists.txt

```
python gen_cmake.py WMuehle --std 20 --tests --presets --cmake-min 3.22 --win-system-dll d3dcompiler_47.dll --force \
  -d "dawn=git+https://github.com/google/dawn.git#v20261026.205545,target=webgpu_dawn,submodules=none,set=DAWN_FETCH_DEPENDENCIES=ON+DAWN_BUILD_MONOLITHIC_LIBRARY=STATIC+DAWN_BUILD_SAMPLES=OFF+DAWN_BUILD_TESTS=OFF+TINT_BUILD_CMD_TOOLS=OFF+TINT_BUILD_TESTS=OFF+TINT_BUILD_DOCS=OFF+DAWN_USE_GLFW=OFF"
```
