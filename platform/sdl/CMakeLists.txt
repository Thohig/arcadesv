# Shell shared by the desktop development build and the web build.
add_library(msnt_common STATIC
    ${CMAKE_SOURCE_DIR}/platform/common/render8.c
    ${CMAKE_SOURCE_DIR}/platform/common/scene.c
    ${CMAKE_SOURCE_DIR}/platform/common/font_data.c)
target_include_directories(msnt_common PUBLIC ${CMAKE_SOURCE_DIR}/platform/common)
target_link_libraries(msnt_common PUBLIC msnt_core)

add_executable(msnt main.c)
target_link_libraries(msnt msnt_common msnt_levels)

if(EMSCRIPTEN)
    # The web build: index.html, index.js and index.wasm, ready for GitHub Pages.
    set_target_properties(msnt PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    target_compile_options(msnt PRIVATE -sUSE_SDL=2)
    target_link_options(msnt PRIVATE
        -sUSE_SDL=2
        -sALLOW_MEMORY_GROWTH=0
        -sINITIAL_MEMORY=16MB
        -sENVIRONMENT=web
        --shell-file ${CMAKE_SOURCE_DIR}/platform/web/shell.html)
    set_property(TARGET msnt APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/platform/web/shell.html)
else()
    find_package(SDL2 REQUIRED)
    target_link_libraries(msnt SDL2::SDL2)
endif()
