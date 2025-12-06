cmake_minimum_required(VERSION 3.20)
project(pamac-cpp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ============================================================================
# Build Options
# ============================================================================

option(PAMAC_CPP_BUNDLE_LIBPAMAC 
    "Bundle libpamac statically into shared library (ON) or use header-only wrapper with system libpamac (OFF)" 
    OFF)

option(PAMAC_CPP_BUILD_EXAMPLES "Build examples" ON)

# ============================================================================
# Dependencies
# ============================================================================

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB REQUIRED IMPORTED_TARGET glib-2.0 gobject-2.0 gio-2.0)
pkg_check_modules(SIGCPP REQUIRED IMPORTED_TARGET sigc++-3.0)
pkg_check_modules(ALPM REQUIRED IMPORTED_TARGET libalpm)
pkg_check_modules(SOUP REQUIRED IMPORTED_TARGET libsoup-3.0)

# ============================================================================
# Mode 1: BUNDLED - Shared library with embedded static libpamac
# ============================================================================

if(PAMAC_CPP_BUNDLE_LIBPAMAC)
    message(STATUS "Building BUNDLED mode: libpamac-cpp.so with embedded libpamac")
    
    # Build static libpamac
    include(cmake/BuildLibpamac.cmake)
    
    # The build script sets these variables, use them directly
    set(LIBPAMAC_STATIC_LIB "${LIBPAMAC_BUILD_DIR}/src/libpamac.a")
    
    if(NOT EXISTS "${LIBPAMAC_STATIC_LIB}")
        message(FATAL_ERROR "libpamac static library not found at: ${LIBPAMAC_STATIC_LIB}")
    endif()
    
    message(STATUS "  Using static libpamac: ${LIBPAMAC_STATIC_LIB}")
    
    # Create the bundled shared library (header-only C++ with embedded libpamac)
    # We need a minimal .cpp to create the shared library
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/pamac_cpp_stub.cpp 
        "// Stub file to create shared library with embedded libpamac\n")
    
    add_library(pamac-cpp SHARED
        ${CMAKE_CURRENT_BINARY_DIR}/pamac_cpp_stub.cpp
    )
    
    target_include_directories(pamac-cpp
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<BUILD_INTERFACE:${LIBPAMAC_INCLUDE_DIR}>
            $<INSTALL_INTERFACE:include>
    )
    
    target_link_libraries(pamac-cpp
        PRIVATE
            ${LIBPAMAC_STATIC_LIB}  # Embedded static libpamac
        PUBLIC
            PkgConfig::GLIB
            PkgConfig::SIGCPP
            PkgConfig::ALPM
            PkgConfig::SOUP
    )
    
    # Embed static lib (don't hide symbols yet, they're needed by templates)
    target_link_options(pamac-cpp PRIVATE
        -Wl,--whole-archive ${LIBPAMAC_STATIC_LIB} -Wl,--no-whole-archive
    )
    
    # Hide internal symbols, expose only C++ API
    set_target_properties(pamac-cpp PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION 1
        OUTPUT_NAME pamac-cpp
    )
    
    target_compile_features(pamac-cpp PUBLIC cxx_std_23)
    
    message(STATUS "  Output: libpamac-cpp.so (contains libpamac + C++ wrapper)")

# ============================================================================
# Mode 2: HEADER-ONLY - Thin wrapper using system libpamac
# ============================================================================

else()
    message(STATUS "Building HEADER-ONLY mode: thin wrapper for system libpamac")
    
    # Find system libpamac
    pkg_check_modules(PAMAC REQUIRED IMPORTED_TARGET pamac)
    
    # Create header-only interface library
    add_library(pamac-cpp INTERFACE)
    
    target_include_directories(pamac-cpp
        INTERFACE
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>
    )
    
    target_link_libraries(pamac-cpp
        INTERFACE
            PkgConfig::PAMAC
            PkgConfig::GLIB
            PkgConfig::SIGCPP
            PkgConfig::ALPM
            PkgConfig::SOUP
    )
    
    target_compile_features(pamac-cpp INTERFACE cxx_std_23)
    
    message(STATUS "  Output: header-only library (links to system libpamac.so)")
    
endif()

# ============================================================================
# Common Configuration
# ============================================================================

add_library(pamac::pamac-cpp ALIAS pamac-cpp)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# Installation
# ============================================================================

include(GNUInstallDirs)

install(TARGETS pamac-cpp
    EXPORT pamacTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/pamac
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Generate and install pkg-config file
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/pamac-cpp.pc.in
    ${CMAKE_CURRENT_BINARY_DIR}/pamac-cpp.pc
    @ONLY
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/pamac-cpp.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)

# Generate and install CMake config files
include(CMakePackageConfigHelpers)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/pamac-cppConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/pamacConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/pamac-cppConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pamac-cpp
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/pamac-cppConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/pamac-cppConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pamac-cpp
)

install(EXPORT pamacTargets
    FILE pamac-cppTargets.cmake
    NAMESPACE pamac::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pamac-cpp
)

# ============================================================================
# Examples
# ============================================================================

if(PAMAC_CPP_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

