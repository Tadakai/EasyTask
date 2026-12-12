cmake_minimum_required(VERSION 3.22)
project(EasyTask VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Test)
find_package(X11 REQUIRED)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_library(easytask_core STATIC
    src/core/macro_file.cpp
    src/core/playback.cpp
    src/core/step.cpp
    src/core/step_json.cpp
)
target_include_directories(easytask_core PUBLIC src)
target_link_libraries(easytask_core PUBLIC Qt6::Core)

add_library(easytask_system STATIC
    src/system/command.cpp
    src/system/desktop_entry.cpp
    src/system/environment.cpp
    src/system/keyboard_detect.cpp
    src/system/keyboard_parsers.cpp
    src/system/program_catalog.cpp
)
target_include_directories(easytask_system PUBLIC src)
target_link_libraries(easytask_system PUBLIC Qt6::Core)

if(NOT X11_Xtst_FOUND)
    message(FATAL_ERROR "libXtst (XTest and XRecord) is required")
endif()

add_library(easytask_x11 STATIC
    src/x11/connection.cpp
    src/x11/input_recorder.cpp
    src/x11/isolated_screen.cpp
    src/x11/isolated_screen_windows.cpp
    src/x11/screen_player.cpp
    src/x11/window_title.cpp
)
target_include_directories(easytask_x11 PUBLIC src)
target_link_libraries(easytask_x11
    PUBLIC easytask_core easytask_system
    PRIVATE X11::X11 X11::Xtst)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
