cmake_minimum_required(VERSION 3.16)
project(midsommarnattens_tjuv C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra -pedantic -Wno-unused-parameter)
endif()

option(MSNT_TESTS "Build the core tests" ON)
option(MSNT_SDL "Build the SDL2 shell (desktop or Emscripten)" ON)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

# ---- core: portable C99, no platform code ----
add_library(msnt_core STATIC
    core/fixed.c
    core/physics.c
    core/actors.c
    core/game.c
    core/level.c
    core/strings.c
    core/strings_sv.c)
target_include_directories(msnt_core PUBLIC core)

# ---- levels: Tiled maps converted at build time and linked in as C arrays ----
set(MSNT_LEVELS tjarnen_3_1)
set(level_sources)
foreach(lvl ${MSNT_LEVELS})
    set(src ${CMAKE_SOURCE_DIR}/assets/levels/${lvl}.tmx)
    set(out_lvl ${CMAKE_BINARY_DIR}/levels/${lvl}.lvl)
    set(out_c ${CMAKE_BINARY_DIR}/levels/${lvl}.c)
    add_custom_command(
        OUTPUT ${out_lvl} ${out_c}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/levels
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/build_level.py ${src} ${out_lvl} ${out_c} level_${lvl}
        DEPENDS ${src} ${CMAKE_SOURCE_DIR}/tools/build_level.py
        COMMENT "Building level ${lvl}")
    list(APPEND level_sources ${out_c})
endforeach()
add_library(msnt_levels STATIC ${level_sources})

# ---- tests ----
if(MSNT_TESTS AND NOT EMSCRIPTEN)
    enable_testing()
    add_executable(core_tests tests/test_main.c tests/test_core.c tests/test_rules.c)
    target_link_libraries(core_tests msnt_core msnt_levels)
    add_test(NAME core_tests COMMAND core_tests)
endif()

# ---- SDL2 shell: desktop development build, and the web build through Emscripten ----
if(MSNT_SDL)
    add_subdirectory(platform/sdl)
endif()
