# Desktop development shell. It shows the 8-bit frame that the Mac version will draw.
add_library(msnt_common STATIC
    ${CMAKE_SOURCE_DIR}/platform/common/render8.c
    ${CMAKE_SOURCE_DIR}/platform/common/scene.c
    ${CMAKE_SOURCE_DIR}/platform/common/font_data.c)
target_include_directories(msnt_common PUBLIC ${CMAKE_SOURCE_DIR}/platform/common)
target_link_libraries(msnt_common PUBLIC msnt_core)

add_executable(msnt main.c)
target_link_libraries(msnt msnt_common msnt_levels)

find_package(SDL2 REQUIRED)
target_link_libraries(msnt SDL2::SDL2)
