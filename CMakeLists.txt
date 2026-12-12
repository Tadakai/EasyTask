cmake_minimum_required(VERSION 3.22)
project(EasyTask VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Test)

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

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
