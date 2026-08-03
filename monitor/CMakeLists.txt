cmake_minimum_required(VERSION 3.20)

# ── Yocto SDK toolchain ──────────────────────────────────────────────────
# Source the SDK before running cmake:
#   source /opt/kessel/<sdk>/environment-setup-cortexa35-p700-quad-keysight-linux
# That script exports CMAKE_TOOLCHAIN_FILE; pick it up so -DCMAKE_TOOLCHAIN_FILE
# is not required on the command line.
if(DEFINED ENV{CMAKE_TOOLCHAIN_FILE} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{CMAKE_TOOLCHAIN_FILE}" CACHE FILEPATH
        "Yocto SDK toolchain (from environment-setup-* script)")
endif()

project(nm-monitor
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# ── pkg-config: point at target sysroot, not host ────────────────────────
if(DEFINED ENV{PKG_CONFIG_SYSROOT_DIR})
    set(ENV{PKG_CONFIG_SYSROOT_DIR} "$ENV{PKG_CONFIG_SYSROOT_DIR}")
endif()
if(DEFINED ENV{PKG_CONFIG_PATH})
    set(ENV{PKG_CONFIG_PATH} "$ENV{PKG_CONFIG_PATH}")
endif()

# ── dependencies ─────────────────────────────────────────────────────────
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBNM REQUIRED IMPORTED_TARGET libnm)

# ── target ───────────────────────────────────────────────────────────────
add_executable(nm-monitor nm-monitor.cpp)

target_compile_options(nm-monitor PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_link_libraries(nm-monitor PRIVATE
    PkgConfig::LIBNM
)

# ── install ───────────────────────────────────────────────────────────────
include(GNUInstallDirs)
install(TARGETS nm-monitor
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# ── summary ───────────────────────────────────────────────────────────────
message(STATUS "Toolchain  : ${CMAKE_TOOLCHAIN_FILE}")
message(STATUS "Sysroot    : ${CMAKE_SYSROOT}")
message(STATUS "Compiler   : ${CMAKE_CXX_COMPILER}")
message(STATUS "Standard   : C++${CMAKE_CXX_STANDARD} (extensions=${CMAKE_CXX_EXTENSIONS})")
message(STATUS "libnm      : ${LIBNM_VERSION}")
