cmake_minimum_required(VERSION 3.22)
project(IGPU VERSION 1.0.0 LANGUAGES CXX)

# ---- Language settings ----
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # for clangd / IDEs
set_property(GLOBAL PROPERTY USE_FOLDERS ON)  # folders in Visual Studio Solution Explorer

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---- Options ----
option(IGPU_SANITIZE "Enable address+undefined sanitizers" OFF)
option(IGPU_BUILD_TESTS "Build tests" ON)

# ---- Shared library: code from fetched static libraries must be position independent ----
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ---- MSVC: large template-heavy libraries (e.g. Dawn) exceed the default object-file limit ----
if(MSVC)
  add_compile_options(/bigobj)
endif()

# ---- Sanitizers: applied globally *before* the dependencies, so fetched/subdir
#      libraries are compiled with exactly the same flags as your code ----
if(IGPU_SANITIZE)
  if(MSVC)
    # AddressSanitizer on MSVC conflicts with the default /RTC1 debug flag
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    add_compile_options(/fsanitize=address)
    add_link_options(/INCREMENTAL:NO)
  else()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  endif()
endif()

# ---- Dependencies ----
# WebGPU (git): https://github.com/google/dawn.git @ v20261026.205545
include(FetchContent)
set(DAWN_FETCH_DEPENDENCIES "ON" CACHE BOOL "" FORCE)
set(DAWN_BUILD_MONOLITHIC_LIBRARY "STATIC" CACHE STRING "" FORCE)
set(DAWN_BUILD_SAMPLES "OFF" CACHE BOOL "" FORCE)
set(DAWN_BUILD_TESTS "OFF" CACHE BOOL "" FORCE)
set(TINT_BUILD_CMD_TOOLS "OFF" CACHE BOOL "" FORCE)
set(TINT_BUILD_TESTS "OFF" CACHE BOOL "" FORCE)
set(TINT_BUILD_DOCS "OFF" CACHE BOOL "" FORCE)
set(DAWN_USE_GLFW "OFF" CACHE BOOL "" FORCE)
set(DAWN_FORCE_SYSTEM_COMPONENT_LOAD "ON" CACHE BOOL "" FORCE)
FetchContent_Declare(WebGPU
  GIT_REPOSITORY https://github.com/google/dawn.git
  GIT_TAG        v20261026.205545
  GIT_SHALLOW    ON
  GIT_SUBMODULES ""
)
FetchContent_MakeAvailable(WebGPU)

# ---- Sources (CMake re-globs automatically when files are added) ----
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

# ---- Headers (listed so they show up in Solution Explorer / IDE target views) ----
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h
  ${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp)

add_library(IGPU SHARED ${SOURCES} ${HEADERS})

if(SOURCES OR HEADERS)
  source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${SOURCES} ${HEADERS})
endif()

# ---- DLL/shared library exports: use IGPU_EXPORT on everything that is public ----
#      #include "igpu_export.h"   then   IGPU_EXPORT void my_function();
#      (without it a Windows DLL exports nothing and no .lib import library is created)
include(GenerateExportHeader)
set_target_properties(IGPU PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
generate_export_header(IGPU)
target_include_directories(IGPU PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>)

target_include_directories(IGPU PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
  $<INSTALL_INTERFACE:include>
)

# PRIVATE: dependencies stay inside the DLL. Use PUBLIC only if your public headers expose their types.
target_link_libraries(IGPU PRIVATE
  webgpu_dawn
)

# ---- Windows: copy system DLLs next to the binary ----
if(WIN32)
  find_file(IGPU_SYSDLL_D3DCOMPILER_47 d3dcompiler_47.dll PATHS "$ENV{SystemRoot}/System32" NO_DEFAULT_PATH)
  if(IGPU_SYSDLL_D3DCOMPILER_47)
    add_custom_command(TARGET IGPU POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "${IGPU_SYSDLL_D3DCOMPILER_47}" "$<TARGET_FILE_DIR:IGPU>"
      VERBATIM)
  else()
    message(WARNING "d3dcompiler_47.dll not found in System32")
  endif()
endif()

# ---- Warnings & Windows/MSVC settings ----
if(MSVC)
  target_compile_options(IGPU PRIVATE /W4 /utf-8 /Zc:__cplusplus)
  if(CMAKE_GENERATOR MATCHES "Visual Studio")
    target_compile_options(IGPU PRIVATE /MP)  # parallel compilation
  endif()
else()
  target_compile_options(IGPU PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(WIN32)
  target_compile_definitions(IGPU PRIVATE NOMINMAX)  # keep std::min/std::max usable with windows.h
endif()

# ---- Tests ----
if(IGPU_BUILD_TESTS AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt)
  enable_testing()
  add_subdirectory(tests)
endif()
