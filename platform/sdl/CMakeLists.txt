# Desktop development shell. It shows the 8-bit frame that the Mac version will draw.
add_executable(msnt main.c)
find_package(SDL2 REQUIRED)
target_link_libraries(msnt msnt_common msnt_levels SDL2::SDL2)
