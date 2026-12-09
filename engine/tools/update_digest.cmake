execute_process(
    COMMAND "${GENERATE_DIGEST}" "${PLUGIN_DIR}"
    OUTPUT_VARIABLE digest
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "generate_digest failed for ${PLUGIN_DIR}")
endif()

execute_process(
    COMMAND "${PYTHON}" "${WRITE_DIGEST}" "${PLUGIN_DIR}/plugin.json" "${digest}"
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "write_digest.py failed for ${PLUGIN_DIR}")
endif()

file(WRITE "${STAMP}" "${digest}")
