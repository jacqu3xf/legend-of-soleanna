# Recompiles Khronos' Core.xex, which hooks into the game at start-up.
project("SoleannaLib")

set(SOLEANNA_CORE_XEX "" CACHE FILEPATH "Core.xex from Khronos Resources")
if (NOT SOLEANNA_CORE_XEX)
    return()
endif()

add_compile_options(-fno-strict-aliasing)
if (WIN32)
    add_compile_options(/fp:strict)
else()
    add_compile_options(-ffp-model=strict)
endif()

set(CORE_DIR "${CMAKE_CURRENT_BINARY_DIR}")
set(CORE_PLAIN_XEX "${CORE_DIR}/patched/Core.xex")
set(CORE_OUT_DIR "${CORE_DIR}/generated/core")
set(CORE_CONFIG "${CORE_DIR}/Core.toml")
set(CORE_SWITCH_TABLE "${CMAKE_CURRENT_SOURCE_DIR}/config/core_switch_table.toml")
set(CORE_PPC_CONTEXT "${MARATHON_RECOMP_TOOLS_ROOT}/XenonRecomp/XenonUtils/ppc_context.h")
file(MAKE_DIRECTORY "${CORE_DIR}/patched" "${CORE_OUT_DIR}")

# XenonRecomp wants paths relative to the config file directory.
file(RELATIVE_PATH CORE_IN_XEX_REL "${CORE_DIR}" "${CORE_PLAIN_XEX}")
file(RELATIVE_PATH CORE_OUT_DIR_REL "${CORE_DIR}" "${CORE_OUT_DIR}")
file(RELATIVE_PATH CORE_IN_SWITCH_TABLE_REL "${CORE_DIR}" "${CORE_SWITCH_TABLE}")
configure_file("config/Core.toml.in" "${CORE_CONFIG}" @ONLY)

add_custom_command(
    OUTPUT "${CORE_PLAIN_XEX}"
    COMMAND $<TARGET_FILE:xexpatch> "${SOLEANNA_CORE_XEX}" "${CORE_PLAIN_XEX}"
    DEPENDS xexpatch "${SOLEANNA_CORE_XEX}"
    VERBATIM
)

set(CORE_SOURCES
    "${CORE_OUT_DIR}/ppc_config.h"
    "${CORE_OUT_DIR}/ppc_context.h"
    "${CORE_OUT_DIR}/ppc_func_mapping.cpp"
    "${CORE_OUT_DIR}/ppc_recomp_shared.h"
)
foreach(i RANGE 0 55)
    list(APPEND CORE_SOURCES "${CORE_OUT_DIR}/ppc_recomp.${i}.cpp")
endforeach()

add_custom_command(
    OUTPUT ${CORE_SOURCES}
    COMMAND $<TARGET_FILE:XenonRecomp> "${CORE_CONFIG}" "${CORE_PPC_CONTEXT}"
    COMMAND ${CMAKE_COMMAND} "-DCORE_OUT_DIR=${CORE_OUT_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/core/rename_aliases.cmake"
    DEPENDS XenonRecomp "${CMAKE_CURRENT_SOURCE_DIR}/core/rename_aliases.cmake" "${CORE_CONFIG}" "${CORE_PPC_CONTEXT}" "${CORE_SWITCH_TABLE}" "${CORE_PLAIN_XEX}"
    USES_TERMINAL
)

add_library(SoleannaLib ${CORE_SOURCES})
target_include_directories(SoleannaLib PRIVATE "${MARATHON_RECOMP_TOOLS_ROOT}/XenonRecomp/thirdparty/simde")
target_compile_definitions(SoleannaLib PRIVATE "SOLEANNA_GAME_PPC_CONFIG=\"${CMAKE_BINARY_DIR}/MarathonRecompLib/generated/ppc/ppc_config.h\"")
target_compile_options(SoleannaLib PRIVATE "/FI${CMAKE_CURRENT_SOURCE_DIR}/core/core_names.h")
target_precompile_headers(SoleannaLib PRIVATE "${CORE_OUT_DIR}/ppc_recomp_shared.h")
add_dependencies(SoleannaLib MarathonRecompLib)
target_compile_definitions(SoleannaLib PUBLIC SOLEANNA_CORE)
