# Gathers the backgrounds' skivor.json (the layers made in slices, tools/bg_blender) into one
# file, site/bg/skivor.json: { "<set>": { "l3": 3, ... }, ... }. The page reads that one file
# and no longer asks every set for its own, which most sets do not have (a 404 in the console).
#   cmake -DBG=<site>/bg -P skivor.cmake
file(GLOB sets RELATIVE ${BG} ${BG}/*/skivor.json)
list(SORT sets)
set(out "{")
set(sep "")
foreach(f ${sets})
    get_filename_component(name ${f} DIRECTORY)
    file(READ ${BG}/${f} one)
    string(STRIP "${one}" one)
    string(APPEND out "${sep}\n  \"${name}\": ${one}")
    set(sep ",")
endforeach()
file(WRITE ${BG}/skivor.json "${out}\n}\n")
