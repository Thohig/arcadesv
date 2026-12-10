# Mac OS 7.5 and later on PowerPC. Configure with Retro68's PowerPC toolchain file:
#   cmake -S . -B build-mac -DCMAKE_TOOLCHAIN_FILE=<Retro68-build>/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake
# Output: Midsommarnattens tjuv.bin (MacBinary) and .dsk (a disk image with the application).
add_application(MSNT main.c macnet.c msnt.r CREATOR MSNT)
target_link_libraries(MSNT msnt_common msnt_levels msnt_net)
set_target_properties(MSNT PROPERTIES COMPILE_OPTIONS "-ffunction-sections;-O2")
target_link_options(MSNT PRIVATE -Wl,-gc-sections)

# The cross-play self-test (tests/selftest.c) as a console application: its output must
# match core_selftest on a modern computer and the WebAssembly version.
add_application(MSNTSelftest ${CMAKE_SOURCE_DIR}/tests/selftest.c CONSOLE)
target_link_libraries(MSNTSelftest msnt_core msnt_levels)

# What a frame costs to draw on this Mac, at both detail levels (platform/common/bench.c).
set(COMMON ${CMAKE_SOURCE_DIR}/platform/common)
add_application(MSNTBench ${COMMON}/bench.c ${COMMON}/render8.c ${COMMON}/scene.c ${COMMON}/menu.c ${COMMON}/font_data.c
    ${COMMON}/font_small.c ${COMMON}/art_data.c bench.r CONSOLE)
target_include_directories(MSNTBench PRIVATE ${COMMON})
target_compile_definitions(MSNTBench PRIVATE MSNT_STATS MSNT_MAC)
target_link_libraries(MSNTBench msnt_core msnt_levels)
set_target_properties(MSNTBench PROPERTIES COMPILE_OPTIONS "-O2")
