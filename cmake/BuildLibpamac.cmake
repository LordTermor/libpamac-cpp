# BuildLibpamac.cmake
# Fetches and builds libpamac using meson with plugins disabled

include(FetchContent)

# Fetch libpamac from GitHub
FetchContent_Declare(
    libpamac
    GIT_REPOSITORY https://github.com/manjaro/libpamac
    GIT_TAG        master  # or specific version tag
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(libpamac)

set(LIBPAMAC_SOURCE_DIR ${libpamac_SOURCE_DIR})
set(LIBPAMAC_BUILD_DIR ${libpamac_BINARY_DIR})

# Apply patch to disable plugin loading when plugins are disabled
# Check if patch is already applied by looking for guard in the file
file(READ "${LIBPAMAC_SOURCE_DIR}/src/pamac_config.vala" PAMAC_CONFIG_CONTENT)
string(FIND "${PAMAC_CONFIG_CONTENT}" "#if ENABLE_AUR" PATCH_APPLIED)

if(PATCH_APPLIED EQUAL -1)
    message(STATUS "Applying patch to disable plugin loading guards...")
    find_program(PATCH_EXECUTABLE patch REQUIRED)
    execute_process(
        COMMAND ${PATCH_EXECUTABLE} -p1 -i ${CMAKE_CURRENT_LIST_DIR}/disable-plugins.patch
        WORKING_DIRECTORY ${LIBPAMAC_SOURCE_DIR}
        RESULT_VARIABLE PATCH_RESULT
        OUTPUT_VARIABLE PATCH_OUTPUT
        ERROR_VARIABLE PATCH_ERROR
    )
    
    if(NOT PATCH_RESULT EQUAL 0)
        message(FATAL_ERROR "Patch failed:\n${PATCH_ERROR}")
    else()
        message(STATUS "Patch applied successfully")
    endif()
else()
    message(STATUS "Patch already applied, skipping...")
endif()

# Check if build is needed
if(NOT EXISTS "${LIBPAMAC_BUILD_DIR}/build.ninja")
    # Find meson
    find_program(MESON_EXECUTABLE meson REQUIRED)
    
    # Configure libpamac with meson (all plugins disabled, static library)
    message(STATUS "Configuring libpamac with meson...")
    execute_process(
        COMMAND ${MESON_EXECUTABLE} setup
            --prefix=${CMAKE_INSTALL_PREFIX}
            --libdir=lib
            --default-library=static
            -Denable-aur=false
            -Denable-appstream=false
            -Denable-snap=false
            -Denable-flatpak=false
            ${LIBPAMAC_BUILD_DIR}
            ${LIBPAMAC_SOURCE_DIR}
        RESULT_VARIABLE MESON_SETUP_RESULT
        OUTPUT_VARIABLE MESON_SETUP_OUTPUT
        ERROR_VARIABLE MESON_SETUP_ERROR
    )
    
    if(NOT MESON_SETUP_RESULT EQUAL 0)
        message(FATAL_ERROR "Meson setup failed:\n${MESON_SETUP_ERROR}")
    endif()
    
    # Build libpamac
    message(STATUS "Building libpamac...")
    execute_process(
        COMMAND ${MESON_EXECUTABLE} compile -C ${LIBPAMAC_BUILD_DIR}
        RESULT_VARIABLE MESON_COMPILE_RESULT
        OUTPUT_VARIABLE MESON_COMPILE_OUTPUT
        ERROR_VARIABLE MESON_COMPILE_ERROR
    )
    
    if(NOT MESON_COMPILE_RESULT EQUAL 0)
        message(FATAL_ERROR "Meson compile failed:\n${MESON_COMPILE_ERROR}")
    endif()
    
    message(STATUS "libpamac build complete")
else()
    message(STATUS "libpamac already built, skipping...")
endif()

# Export paths for use in parent CMakeLists.txt
# Set in both current scope (for messages) and parent scope (for use in CMakeLists.txt)
set(LIBPAMAC_INCLUDE_DIR ${LIBPAMAC_SOURCE_DIR}/src)
set(LIBPAMAC_LIBRARY_DIR ${LIBPAMAC_BUILD_DIR}/src)
set(LIBPAMAC_GIR_DIR ${LIBPAMAC_BUILD_DIR}/src)
set(LIBPAMAC_BUILD_DIR ${LIBPAMAC_BUILD_DIR} PARENT_SCOPE)
set(LIBPAMAC_INCLUDE_DIR ${LIBPAMAC_INCLUDE_DIR} PARENT_SCOPE)
set(LIBPAMAC_LIBRARY_DIR ${LIBPAMAC_LIBRARY_DIR} PARENT_SCOPE)
set(LIBPAMAC_GIR_DIR ${LIBPAMAC_GIR_DIR} PARENT_SCOPE)

message(STATUS "  Include dir: ${LIBPAMAC_INCLUDE_DIR}")
message(STATUS "  Library dir: ${LIBPAMAC_LIBRARY_DIR}")
