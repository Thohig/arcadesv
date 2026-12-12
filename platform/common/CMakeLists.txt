# Shared by the shells that draw the 8-bit frame (SDL desktop and Mac OS).
add_library(msnt_common STATIC render8.c scene.c menu.c titleshow.c music.c font_data.c sfx.c art_data.c font_small.c takeover.c records.c)
target_include_directories(msnt_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(msnt_common PUBLIC msnt_levels msnt_core)
