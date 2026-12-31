# core_names.h renames the helpers that Core.xex shares with the game, but macros don't
# reach the names inside alias("..."). Rename those in the generated code.
file(GLOB SOURCES "${CORE_OUT_DIR}/ppc_recomp.*.cpp")
foreach(SOURCE ${SOURCES})
    file(STRINGS "${SOURCE}" FOUND REGEX "alias\\(\"__imp__(_xstart|__save|__rest)" LIMIT_COUNT 1)
    if (FOUND)
        file(READ "${SOURCE}" CONTENT)
        foreach(NAME "_xstart" "__save" "__rest")
            string(REPLACE "alias(\"__imp__${NAME}" "alias(\"core__imp__${NAME}" CONTENT "${CONTENT}")
        endforeach()
        file(WRITE "${SOURCE}" "${CONTENT}")
    endif()
endforeach()
