
cmake_minimum_required(VERSION 3.15)
project(nm_sample C)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBNM REQUIRED libnm)

add_executable(nm_sample main.c)

target_include_directories(nm_sample PRIVATE ${LIBNM_INCLUDE_DIRS})
target_link_libraries(nm_sample ${LIBNM_LIBRARIES})
