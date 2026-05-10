include(${CMAKE_CURRENT_LIST_DIR}/embed_shader.cmake)

set(_TMP1 "${EMBED_OUT}.vert.tmp")
set(_TMP2 "${EMBED_OUT}.frag.tmp")

embed_text_file(${EMBED_VERT_SRC} ${_TMP1} TERRAIN_VERT_SRC)
embed_text_file(${EMBED_FRAG_SRC} ${_TMP2} TERRAIN_FRAG_SRC)

file(READ ${_TMP1} _A)
file(READ ${_TMP2} _B)
file(WRITE ${EMBED_OUT}
"#ifndef MAPGENQ_DEMO3D_SHADERS_H
#define MAPGENQ_DEMO3D_SHADERS_H

${_A}
${_B}
#endif
")
file(REMOVE ${_TMP1} ${_TMP2})
