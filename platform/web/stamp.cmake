# Marks the page's core files with a checksum of the core, so a browser never pairs a new page
# with an old core.js or core.wasm from its cache (or the other way round).
# Usage: cmake -DSITE=<site dir> -P stamp.cmake, after index.html is copied in.
file(SHA1 ${SITE}/core.wasm wasm_sum)
file(SHA1 ${SITE}/core.js js_sum)
string(SUBSTRING "${wasm_sum}${js_sum}" 0 12 stamp)
file(READ ${SITE}/index.html page)
string(REPLACE "@CORE_STAMP@" "${stamp}" page "${page}")
file(WRITE ${SITE}/index.html "${page}")
