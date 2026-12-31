project("xexinfo")
set(CMAKE_CXX_STANDARD 20)

add_executable(xexinfo
    "xexinfo.cpp"
)

target_link_libraries(xexinfo PRIVATE
    XenonUtils
    fmt::fmt
)
