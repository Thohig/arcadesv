cmake_minimum_required(VERSION 3.16)
project(midsommarnattens_tjuv C)
if(CMAKE_SYSTEM_NAME MATCHES "Retro")
    enable_language(CXX) # Retro68's console library, used by the self-test application
endif()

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
    core/ride.c
    core/encounter.c
    core/tomte.c
    core/helper.c
    core/secret.c
    core/mood.c
    core/rade.c
    core/ring.c
    core/troll.c
    core/hinder.c
    core/kulle.c
    core/bonus.c
    core/mara.c
    core/stone.c
    core/figure.c
    core/seed.c core/bog.c
    core/chase.c
    core/horse.c
    core/bot.c
    core/level.c
    core/strings.c
    core/strings_sv.c
    core/strings_sv_jul.c
    core/strings_sv_pair.c
    core/strings_sv_trio.c
    core/strings_en.c
    core/strings_en_jul.c
    core/strings_en_pair.c
    core/strings_en_trio.c)
target_include_directories(msnt_core PUBLIC core)

# ---- levels: Tiled maps converted at build time and linked in as C arrays ----
set(MSNT_LEVELS tradgarden_1_1 tradgarden_1_2 tradgarden_1_3 skogen_2_1 skogen_2_2 skogen_2_3 tjarnen_3_1 tjarnen_3_2 tjarnen_baten tjarnen_3_3 myren_4_1 myren_4_2 myren_4_3 berget_5_1 berget_gangarna berget_5_2 berget_5_3 kullen_6_1 kullen_6_2 kullen_6_3 tradgarden_bonus skogen_bonus tjarnen_bonus myren_bonus berget_bonus kullen_bonus)
set(level_sources)
foreach(lvl ${MSNT_LEVELS})
    set(src ${CMAKE_SOURCE_DIR}/assets/levels/${lvl}.tmx)
    set(out_lvl ${CMAKE_BINARY_DIR}/levels/${lvl}.lvl)
    set(out_c ${CMAKE_BINARY_DIR}/levels/${lvl}.c)
    add_custom_command(
        OUTPUT ${out_lvl} ${out_c}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/levels
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/banor/build_level.py ${src} ${out_lvl} ${out_c} level_${lvl}
        DEPENDS ${src} ${CMAKE_SOURCE_DIR}/tools/banor/build_level.py
        COMMENT "Building level ${lvl}")
    list(APPEND level_sources ${out_c})
endforeach()
# the campaign lives with the level list it walks through
add_library(msnt_levels STATIC ${level_sources} assets/levels/levels.c core/campaign.c)
target_link_libraries(msnt_levels PUBLIC msnt_core)
# network play in lockstep: the same code on every machine, whatever carries the bytes
add_library(msnt_net STATIC platform/net/lockstep.c)
target_include_directories(msnt_net PUBLIC platform/net)
# The relay on the internet is not written in the repository: its number comes from the
# environment (MSNT_RELAY_IP, a secret where GitHub builds the site) or from relay_ip.local
# here, which git leaves out. Without either, only the home relay and AppleTalk are offered.
set(MSNT_RELAY_IP "$ENV{MSNT_RELAY_IP}")
if(NOT MSNT_RELAY_IP AND EXISTS ${CMAKE_SOURCE_DIR}/relay_ip.local)
    file(STRINGS ${CMAKE_SOURCE_DIR}/relay_ip.local MSNT_RELAY_IP LIMIT_COUNT 1)
    string(STRIP "${MSNT_RELAY_IP}" MSNT_RELAY_IP)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/relay_ip.local)
endif()
if(MSNT_RELAY_IP AND NOT MSNT_RELAY_IP MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "MSNT_RELAY_IP must be four numbers, like 1.2.3.4")
endif()
target_compile_definitions(msnt_net PUBLIC MSNT_RELAY_IP="${MSNT_RELAY_IP}")
# The build's number (GitHub's run number where the site is built; 0 here). The Mac version asks
# the relay for a newer one and fetches it; a build numbered 0 never asks.
set(MSNT_BUILD "$ENV{MSNT_BUILD}")
if(NOT MSNT_BUILD MATCHES "^[0-9]+$")
    set(MSNT_BUILD 0)
endif()
target_compile_definitions(msnt_net PUBLIC MSNT_BUILD=${MSNT_BUILD})
target_link_libraries(msnt_net PUBLIC msnt_levels)

# ---- tests ----
if(MSNT_TESTS AND NOT EMSCRIPTEN)
    enable_testing()
    add_executable(core_tests tests/test_main.c tests/test_core.c tests/test_rules.c tests/test_campaign.c
                              tests/test_menu.c platform/common/menu.c platform/common/records.c
                              tests/test_music.c tests/test_music_hq.c platform/common/music.c platform/common/music_hq.c platform/common/takeover.c tests/test_water.c
    tests/test_ride.c tests/test_encounter.c tests/test_together.c tests/test_net.c
    tests/test_garden.c
    tests/test_forest.c
    tests/test_bog.c
    tests/test_berget.c
    tests/test_kullen.c
    tests/test_bonus.c
    tests/test_mara.c
    tests/test_troll.c
    tests/test_hinder.c
    tests/test_cart.c
    tests/test_three.c
    tests/test_trailer.c platform/common/trailer_shots.c platform/common/trailer2_shots.c platform/common/trailer3_shots.c
    tests/test_strings.c platform/common/font_data.c platform/common/font_small.c platform/common/sfx.c
    tests/test_scene.c platform/common/scene.c platform/common/render8.c platform/common/titleshow.c platform/common/art_data.c)
    target_include_directories(core_tests PRIVATE platform/common)
    target_link_libraries(core_tests msnt_core msnt_levels msnt_net m)
    add_test(NAME core_tests COMMAND core_tests)
    add_executable(msnt_music_wav tools/ljud/music_wav.c platform/common/music.c)
    target_include_directories(msnt_music_wav PRIVATE platform/common)
    target_link_libraries(msnt_music_wav msnt_core msnt_levels)
    add_executable(msnt_music_hq_wav tools/ljud/music_hq_wav.c platform/common/music_hq.c platform/common/music.c)
    target_include_directories(msnt_music_hq_wav PRIVATE platform/common)
    target_link_libraries(msnt_music_hq_wav msnt_core msnt_levels m)
    add_executable(msnt_sfx_wav tools/ljud/sfx_wav.c platform/common/sfx.c)
    target_include_directories(msnt_sfx_wav PRIVATE platform/common)
    target_link_libraries(msnt_sfx_wav msnt_core m)
    add_executable(msnt_playtest tools/prov/playtest.c)
    target_link_libraries(msnt_playtest msnt_core msnt_levels)
    add_executable(msnt_fuzz tools/prov/fuzz.c)
    target_link_libraries(msnt_fuzz msnt_core msnt_levels)
    add_executable(msnt_campaign tools/prov/campaign_run.c)
    target_link_libraries(msnt_campaign msnt_core msnt_levels)
    add_executable(core_selftest tests/selftest.c)
    target_link_libraries(core_selftest msnt_core msnt_levels)
endif()

# ---- shells ----
if(EMSCRIPTEN)
    # The web version: the core as WebAssembly, drawn in the prototype's style.
    add_subdirectory(platform/web)
elseif(CMAKE_SYSTEM_NAME MATCHES "Retro")
    # Mac OS 7.5 and later on PowerPC, built with Retro68.
    add_subdirectory(platform/common)
    add_subdirectory(platform/mac)
elseif(MSNT_SDL)
    # Desktop development build: draws the 8-bit frame the Mac version will show.
    add_subdirectory(platform/common)
    add_subdirectory(platform/sdl)
endif()
