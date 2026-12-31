cmake_minimum_required (VERSION 3.20)

if(NOT DEFINED ENV{VCPKG_ROOT})
    message(FATAL_ERROR "VCPKG_ROOT is not defined!")
endif()

set(MARATHON_RECOMP_THIRDPARTY_ROOT ${CMAKE_SOURCE_DIR}/thirdparty)
set(MARATHON_RECOMP_TOOLS_ROOT ${CMAKE_SOURCE_DIR}/tools)
set(CMAKE_CXX_STANDARD 20)
set(BUILD_SHARED_LIBS OFF)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo,Release>:ProgramDatabase>>")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project("MarathonRecomp-ALL")

if (APPLE)
    enable_language(OBJC OBJCXX)
endif()

if (CMAKE_OSX_ARCHITECTURES)
    set(MARATHON_RECOMP_ARCHITECTURE ${CMAKE_OSX_ARCHITECTURES})
elseif(CMAKE_SYSTEM_PROCESSOR)
    set(MARATHON_RECOMP_ARCHITECTURE ${CMAKE_SYSTEM_PROCESSOR})
else()
    set(MARATHON_RECOMP_ARCHITECTURE ${CMAKE_HOST_SYSTEM_PROCESSOR})
endif()
string(TOLOWER "${MARATHON_RECOMP_ARCHITECTURE}" MARATHON_RECOMP_ARCHITECTURE)
message(STATUS "Detected architecture: ${MARATHON_RECOMP_ARCHITECTURE}")

if (MARATHON_RECOMP_ARCHITECTURE STREQUAL "x86_64" OR MARATHON_RECOMP_ARCHITECTURE STREQUAL "amd64")
    # Target Sandy Bridge for all projects
    add_compile_options(
        -march=sandybridge
    )
endif()

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    # Normally only defined by Visual Studio, added for consistency
    add_compile_definitions(_DEBUG)
endif()

if (NOT WIN32)
    # Release has no debug info by default
    add_compile_options("$<$<CONFIG:Release>:-g>")
endif()

add_subdirectory(${MARATHON_RECOMP_THIRDPARTY_ROOT})
# Our changes to submodules are kept as patches, because the submodules belong to upstream.
function(soleanna_patch_submodule patch folder)
    execute_process(
        COMMAND git apply --reverse --check --ignore-whitespace "${CMAKE_SOURCE_DIR}/SoleannaLib/patches/${patch}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/tools/${folder}"
        RESULT_VARIABLE unpatched
        ERROR_QUIET
    )
    if (unpatched)
        execute_process(
            COMMAND git apply --ignore-whitespace "${CMAKE_SOURCE_DIR}/SoleannaLib/patches/${patch}"
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/tools/${folder}"
            COMMAND_ERROR_IS_FATAL ANY
        )
    endif()
endfunction()

soleanna_patch_submodule("xenosrecomp-undeclared-constants.patch" XenosRecomp)
soleanna_patch_submodule("xenonrecomp-blrl.patch" XenonRecomp)

add_subdirectory(${MARATHON_RECOMP_TOOLS_ROOT})

# Include sub-projects.
add_subdirectory("MarathonRecompLib")
add_subdirectory("SoleannaLib")
add_subdirectory("MarathonRecomp")
