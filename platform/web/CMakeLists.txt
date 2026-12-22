# The web version: the core as WebAssembly (core.js + core.wasm) and the page drawn in the
# prototype's style. Everything the page needs is gathered in ${CMAKE_BINARY_DIR}/site.
add_executable(msnt_web web_api.c ${CMAKE_SOURCE_DIR}/platform/common/sfx.c ${CMAKE_SOURCE_DIR}/platform/common/music.c ${CMAKE_SOURCE_DIR}/platform/common/music_hq.c
    ${CMAKE_SOURCE_DIR}/platform/common/titleshow.c ${CMAKE_SOURCE_DIR}/platform/common/takeover.c ${CMAKE_SOURCE_DIR}/platform/common/trailer_shots.c ${CMAKE_SOURCE_DIR}/platform/common/trailer2_shots.c ${CMAKE_SOURCE_DIR}/platform/common/trailer3_shots.c ${CMAKE_SOURCE_DIR}/platform/common/records.c ${CMAKE_SOURCE_DIR}/platform/common/film.c)
target_include_directories(msnt_web PRIVATE ${CMAKE_SOURCE_DIR}/platform/common)
target_link_libraries(msnt_web msnt_core msnt_levels msnt_net)
set_target_properties(msnt_web PROPERTIES OUTPUT_NAME core RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/site)
target_link_options(msnt_web PRIVATE
    -sMODULARIZE=1
    -sEXPORT_NAME=createMsnt
    -sENVIRONMENT=web,node
    -sINITIAL_MEMORY=8MB
    -sALLOW_MEMORY_GROWTH=0
    -sEXPORTED_RUNTIME_METHODS=HEAP16,HEAP32,HEAPU8,HEAPF32,UTF8ToString
    -sEXPORTED_FUNCTIONS=_msnt_init,_msnt_records_buffer,_msnt_records_load,_msnt_records_changed,_msnt_records_missed,_msnt_records_wreath,_msnt_records_lines,_msnt_records_line,_msnt_secret_x,_msnt_secret_found,_msnt_easy,_msnt_easy_on,_msnt_brave,_msnt_matches,_msnt_bot_point,_msnt_new,_msnt_set_pair,_msnt_text_pair,_msnt_text_pair_now,_msnt_language,_msnt_pair,_msnt_player_figure,_msnt_player_count,_msnt_humans,_msnt_step3,_msnt_continue,_msnt_restart_level,_msnt_level_count,_msnt_level_region,_msnt_level_id,_msnt_dream,_msnt_mara,_msnt_mara_glimpse,_msnt_ride_chase,_msnt_rade_twin,_msnt_reread_page,_msnt_players,_msnt_string_ids,_msnt_mode,_msnt_page,_msnt_page_title,_msnt_page_text,_msnt_page_more,_msnt_level,_msnt_background,_msnt_region,_msnt_level_kind,_msnt_wrong_count,_msnt_wrong,_msnt_seed_count,_msnt_seed,_msnt_wind_count,_msnt_wind,_msnt_lantern_count,_msnt_lantern,_msnt_lanterns_lit,_msnt_lily_soft,_msnt_lily_kind,_msnt_holje,_msnt_ring_state,_msnt_ring_light,_msnt_berget,_msnt_troll,_msnt_hole,_msnt_relay_ip,_msnt_hole_count,_msnt_bush,_msnt_fog,_msnt_quag,_msnt_hinder,_msnt_trap,_msnt_horse_bolt,_msnt_bonus_lit,_msnt_cart,_msnt_dawn,_msnt_kulle,_msnt_debug_finale,_msnt_debug_place,_msnt_show_level,_msnt_trailer_count,_msnt_trailer_info,_msnt_trailer_caption,_msnt_trailer_start,_msnt_trailer_step,_msnt_film,_msnt_film_steps,_msnt_saves,_msnt_end_sounds,_msnt_title_show,_msnt_title_sounds,_msnt_title_sfx_ids,_msnt_end_voices,_msnt_progress,_msnt_progress_buffer,_msnt_step,_msnt_snapshot,_msnt_hash,_msnt_selftest,_msnt_selftest_level,_msnt_string,_msnt_room_name,_msnt_layout,_msnt_sfx_count,_msnt_sfx_rate,_msnt_sfx_hq_rate,_msnt_sfx_length,_msnt_sfx,_msnt_sfx_play,_msnt_sfx_pitch,_msnt_music,_msnt_music_hq,_msnt_music_hq_rate,_msnt_music_mood,_msnt_music_song,_msnt_wsfx_count,_msnt_wsfx_length,_msnt_wsfx,_msnt_net_buf,_msnt_net_open,_msnt_net_feed,_msnt_net_take,_msnt_net_status,_msnt_net_started,_msnt_net_me,_msnt_net_host_start,_msnt_net_begin,_msnt_net_local,_msnt_net_bot,_msnt_net_step,_msnt_net_bye,_msnt_net_token,_msnt_net_fingerprint,_msnt_net_peer_lost,_msnt_net_alone,_msnt_takeover,_msnt_music_mode,_msnt_jul,_msnt_helper,_msnt_help_on,_msnt_net_sim,_msnt_net_reconnected,_msnt_net_report,_msnt_view_target,_msnt_art_level_count,_msnt_play_bonus,_msnt_bonus,_msnt_wreath,_msnt_spare,_msnt_bonus_title)

# The guide for old Macs, at mac/ on the site. The relay's plain-http address, for an old Mac's
# own browser, only when the build knows it (CMakeLists.txt, MSNT_RELAY_IP).
set(MAC_EMU "https://infinitemac.org/1996/System%207.5.3%20-%20PowerPC?infinite_hd=false&saved_hd=false&disk_url=https%3A%2F%2Fthohig.github.io%2Farcadesv%2Fmac%2Femu%2F")
set(MAC_EMU_URL "${MAC_EMU}midsommarnattens-tjuv.zip")
set(MAC_SELFTEST_URL "${MAC_EMU}msnt-selftest.zip")
set(MAC_BENCH_URL "${MAC_EMU}msnt-bench.zip")
if(MSNT_RELAY_IP)
    set(MAC_RELAY_HTML "<p>Enklast: öppna <code>http://${MSNT_RELAY_IP}/mac</code> i webbläsaren på den gamla Macen\n(Netscape, iCab eller Internet Explorer) och hämta filen därifrån. Annars:</p>\n")
else()
    set(MAC_RELAY_HTML "")
endif()
string(REPLACE "\\n" "\n" MAC_RELAY_HTML "${MAC_RELAY_HTML}")
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/mac.html ${CMAKE_BINARY_DIR}/site/mac/index.html @ONLY)

# Copied on every build, so edits to the page or the backgrounds always reach site/.
add_custom_target(msnt_web_site ALL
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/index.html ${CMAKE_BINARY_DIR}/site/index.html
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/pad.html ${CMAKE_BINARY_DIR}/site/pad.html
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/tredee ${CMAKE_BINARY_DIR}/site/tredee
    # three.js: only the minified files and the licence (platform/web/three/README.md)
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/site/three
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/three/three.module.min.js ${CMAKE_CURRENT_SOURCE_DIR}/three/three.core.min.js ${CMAKE_CURRENT_SOURCE_DIR}/three/LICENSE ${CMAKE_BINARY_DIR}/site/three/
    COMMAND ${CMAKE_COMMAND} -DSITE=${CMAKE_BINARY_DIR}/site -P ${CMAKE_CURRENT_SOURCE_DIR}/stamp.cmake
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets/backgrounds ${CMAKE_BINARY_DIR}/site/bg
    COMMAND ${CMAKE_COMMAND} -DBG=${CMAKE_BINARY_DIR}/site/bg -P ${CMAKE_CURRENT_SOURCE_DIR}/skivor.cmake
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets/icons ${CMAKE_BINARY_DIR}/site/icons
    DEPENDS msnt_web
    COMMENT "Gathering the web site in site/")
