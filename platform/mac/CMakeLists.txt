# Mac OS 7.5 and later on PowerPC. Configure with Retro68's PowerPC toolchain file:
#   cmake -S . -B build-mac -DCMAKE_TOOLCHAIN_FILE=<Retro68-build>/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake
# Output: Midsommarnattens tjuv.bin (MacBinary) and .dsk (a disk image with the application).
add_application(MSNT main.c msnt.r CREATOR MSNT)
target_link_libraries(MSNT msnt_common msnt_levels)
set_target_properties(MSNT PROPERTIES COMPILE_OPTIONS "-ffunction-sections;-O2")
target_link_options(MSNT PRIVATE -Wl,-gc-sections)

# The cross-play self-test (tests/selftest.c) as a console application: its output must
# match core_selftest on a modern computer and the WebAssembly version.
add_application(MSNTSelftest ${CMAKE_SOURCE_DIR}/tests/selftest.c CONSOLE)
target_link_libraries(MSNTSelftest msnt_core msnt_levels)
