project("modmerge")

find_package(ZLIB REQUIRED)

add_executable(modmerge "modmerge.cpp")
target_link_libraries(modmerge PRIVATE ZLIB::ZLIB)
