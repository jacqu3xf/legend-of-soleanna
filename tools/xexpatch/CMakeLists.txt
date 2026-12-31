project("xexpatch")
set(CMAKE_CXX_STANDARD 20)

add_executable(xexpatch
    "xexpatch.cpp"
)

target_include_directories(xexpatch PRIVATE
    ${MARATHON_RECOMP_TOOLS_ROOT}/XenonRecomp/thirdparty/tiny-AES-c
)

target_link_libraries(xexpatch PRIVATE
    XenonUtils
    fmt::fmt
)
