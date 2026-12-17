# Unit tests (Catch2 v3), built from the same sources as the app except main.cpp.
include(FetchContent)

FetchContent_Declare(Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.7.1
  GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(Catch2)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cpp)
list(FILTER APP_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")

add_executable(IGPU_Tests
  "test.cpp"
  ${APP_SOURCES}
)
target_include_directories(IGPU_Tests PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(IGPU_Tests PRIVATE Catch2::Catch2WithMain webgpu_dawn)

# Dawn (D3D12) needs d3dcompiler_47.dll next to the executable on Windows.
# The variable is set in the top-level CMakeLists.txt.
if(WIN32 AND WMUEHLE_SYSDLL_D3DCOMPILER_47)
  add_custom_command(TARGET IGPU_Tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${WMUEHLE_SYSDLL_D3DCOMPILER_47}" "$<TARGET_FILE_DIR:IGPU_Tests>"
    VERBATIM)
endif()

catch_discover_tests(IGPU_Tests)
