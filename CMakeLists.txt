cmake_minimum_required(VERSION 3.21)
project(GiffyPlus LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

option(VE_ENABLE_WINDOWS_CAPTURE "Build the GDI-based Windows screen capture backend" ${WIN32})

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
include(FetchContent)

# SDL3 -----------------------------------------------------------------------
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.2.8
    GIT_SHALLOW TRUE
)
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL3)

# Dear ImGui (no CMake of its own; we build it as a small static lib) --------
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.8
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)
target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC SDL3::SDL3)

# nlohmann/json (header only, used for Settings + Project (de)serialization) -
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(json)

# FFmpeg: expected to be installed on the system (apt/brew/vcpkg). We look
# for it with pkg-config, which is how it ships on Linux/macOS; on Windows
# point CMAKE_PREFIX_PATH at a vcpkg/ffmpeg-shared build.
find_package(PkgConfig REQUIRED)
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
    libavformat
    libavcodec
    libavfilter
    libavutil
    libswscale
    libswresample
)

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------
file(GLOB_RECURSE VE_SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB_RECURSE VE_HEADERS CONFIGURE_DEPENDS src/*.h)

if(NOT VE_ENABLE_WINDOWS_CAPTURE)
    list(FILTER VE_SOURCES EXCLUDE REGEX ".*ScreenCaptureWindows\\.cpp$")
endif()
if(NOT APPLE)
    list(FILTER VE_SOURCES EXCLUDE REGEX ".*\\.mm$")
endif()

add_executable(GiffyPlus ${VE_SOURCES} ${VE_HEADERS})

target_include_directories(GiffyPlus PRIVATE src)

target_link_libraries(GiffyPlus PRIVATE
    SDL3::SDL3
    imgui
    nlohmann_json::nlohmann_json
    PkgConfig::FFMPEG
)

if(WIN32)
    target_link_libraries(GiffyPlus PRIVATE gdi32 shcore)

    # Build as a GUI-subsystem app so Windows doesn't open a console window.
    # Set -DVE_WINDOWS_CONSOLE=ON to keep the console for debugging.
    option(VE_WINDOWS_CONSOLE "Keep a console window on Windows (debugging)" OFF)
    if(NOT VE_WINDOWS_CONSOLE)
        set_target_properties(GiffyPlus PROPERTIES WIN32_EXECUTABLE ON)
        if(MSVC)
            # Keep using a plain main() instead of WinMain().
            target_link_options(GiffyPlus PRIVATE /ENTRY:mainCRTStartup)
        endif()
    endif()
endif()

if(MSVC)
    target_compile_options(GiffyPlus PRIVATE /W4)
else()
    target_compile_options(GiffyPlus PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

set_target_properties(GiffyPlus PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
