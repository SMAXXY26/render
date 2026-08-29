cmake_minimum_required(VERSION 3.16)
project(render CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Generates build/compile_commands.json, which clangd reads to know the
# include paths and flags for each file. Without it, autocomplete is guesswork.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# -ffast-math is deliberately NOT enabled: we want predictable IEEE semantics.
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -march=native -g")

# Sanitizers must be passed to the linker as well as the compiler, or Debug
# builds compile fine and then fail at link time with missing __asan symbols.
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g -fsanitize=address,undefined")
set(CMAKE_EXE_LINKER_FLAGS_DEBUG "-fsanitize=address,undefined")

# Config mode: /usr/lib/cmake/SDL2/SDL2Config.cmake exists, so this exports the
# SDL2::SDL2 imported target, which carries its own include dirs and link flags.
find_package(SDL2 REQUIRED)

add_executable(render
  src/main.cpp
  src/i_video.cpp
)

# So headers resolve as #include "doomtypes.h" from anywhere in the project.
target_include_directories(render PRIVATE src)
target_link_libraries(render PRIVATE SDL2::SDL2 m)
target_compile_options(render PRIVATE -Wall -Wextra)
