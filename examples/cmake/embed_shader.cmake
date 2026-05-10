# embed_text_file(SOURCE OUTPUT VAR_NAME)
# Reads SOURCE and writes a C header to OUTPUT containing:
#   static const char *VAR_NAME = "...escaped contents...";
function(embed_text_file SOURCE OUTPUT VAR_NAME)
    file(READ ${SOURCE} CONTENT)
    string(REPLACE "\\" "\\\\" CONTENT "${CONTENT}")
    string(REPLACE "\"" "\\\"" CONTENT "${CONTENT}")
    string(REPLACE "\n" "\\n\"\n\"" CONTENT "${CONTENT}")
    file(WRITE ${OUTPUT} "static const char *${VAR_NAME} =\n\"${CONTENT}\";\n")
endfunction()
