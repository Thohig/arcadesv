# Desktop development shell (not for players). It follows main; the Mac's own picture is on mac-1.
add_executable(msnt main.c ${CMAKE_SOURCE_DIR}/platform/common/art_regions.c) # every region's pictures built in
find_package(SDL2 REQUIRED)
target_link_libraries(msnt msnt_common msnt_levels SDL2::SDL2)
if(NOT EMSCRIPTEN)
    target_link_libraries(msnt msnt_net) # network play over TCP (MSNT_NET=host:port)
endif()

# Measures what a frame costs to draw (see platform/common/bench.c). Built from the common
# sources again, with the draw counters on.
set(COMMON ${CMAKE_SOURCE_DIR}/platform/common)
add_executable(msnt_bench ${COMMON}/bench.c ${COMMON}/render8.c ${COMMON}/scene.c ${COMMON}/menu.c ${COMMON}/titleshow.c ${COMMON}/font_data.c
    ${COMMON}/font_small.c ${COMMON}/art_data.c ${COMMON}/art_regions.c)
target_include_directories(msnt_bench PRIVATE ${COMMON})
target_compile_definitions(msnt_bench PRIVATE MSNT_STATS)
target_link_libraries(msnt_bench msnt_core msnt_levels)

# the trailer: shots of the game played by the computer, drawn and mixed as the game does
add_executable(msnt_trailer ${CMAKE_SOURCE_DIR}/tools/trailer/trailer.c ${COMMON}/trailer_shots.c ${COMMON}/trailer2_shots.c ${COMMON}/trailer3_shots.c ${COMMON}/render8.c ${COMMON}/scene.c ${COMMON}/menu.c ${COMMON}/titleshow.c ${COMMON}/font_data.c
    ${COMMON}/font_small.c ${COMMON}/art_data.c ${COMMON}/art_regions.c ${COMMON}/music.c ${COMMON}/sfx.c)
target_include_directories(msnt_trailer PRIVATE ${COMMON})
target_link_libraries(msnt_trailer msnt_core msnt_levels)

# the second trailer, "Välj två" (docs/planer/PLAN_TRAILER2.md, tools/trailer/make_valj_tva.sh)
add_executable(msnt_trailer2 ${CMAKE_SOURCE_DIR}/tools/trailer/trailer2.c ${COMMON}/trailer_shots.c ${COMMON}/trailer2_shots.c ${COMMON}/trailer3_shots.c ${COMMON}/art_regions.c ${COMMON}/music_hq.c)
target_link_libraries(msnt_trailer2 msnt_common msnt_levels)

# the film of the whole game in the Mac's pictures (tools/film/film_mac.c, tools/film/make.sh)
add_executable(msnt_film_mac ${CMAKE_SOURCE_DIR}/tools/film/film_mac.c ${COMMON}/film.c ${COMMON}/art_regions.c)
target_link_libraries(msnt_film_mac msnt_common msnt_levels)
