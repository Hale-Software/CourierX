# CourierX CMake bootstrap module

include_guard(GLOBAL)

# Common compiler configuration options
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/Zc:__cplusplus /permissive-)
endif()

# Map fallback configurations for optimized build configurations
# gersemi: off
set(
        CMAKE_MAP_IMPORTED_CONFIG_RELWITHDEBINFO
        RelWithDebInfo
        Release
        MinSizeRel
        None
        ""
)
set(
        CMAKE_MAP_IMPORTED_CONFIG_MINSIZEREL
        MinSizeRel
        Release
        RelWithDebInfo
        None
        ""
)
set(
        CMAKE_MAP_IMPORTED_CONFIG_RELEASE
        Release
        RelWithDebInfo
        MinSizeRel
        None
        ""
)
# gersemi: on

# Prohibit in-source builds
if("${CMAKE_CURRENT_BINARY_DIR}" STREQUAL "${CMAKE_CURRENT_SOURCE_DIR}")
    message(
            FATAL_ERROR
            "In-source builds of CourierX are not supported. "
            "Specify a build directory via 'cmake -S <SOURCE DIRECTORY> -B <BUILD_DIRECTORY>' instead."
    )
    file(REMOVE_RECURSE "${CMAKE_CURRENT_SOURCE_DIR}/CMakeCache.txt" "${CMAKE_CURRENT_SOURCE_DIR}/CMakeFiles")
endif()

# Set default global project variables
set(COURIERX_COMPANY_NAME "Hale Software")
set(COURIERX_PRODUCT_NAME "CourierX")
set(COURIERX_WEBSITE "https://github.com/Hale-Software/CourierX")
set(COURIERX_COMMENTS "A cross-platform email client for desktop.")
set(COURIERX_LEGAL_COPYRIGHT "(C) Hale Software")
set(COURIERX_CMAKE_VERSION 3.0.0)

# Set variables from environment
set(GOOGLE_CLIENT_ID "$ENV{GOOGLE_CLIENT_ID}" CACHE STRING "Google OAuth Client ID")
set(GOOGLE_CLIENT_SECRET "$ENV{GOOGLE_CLIENT_SECRET}" CACHE STRING "Google OAuth Client Secret")

# Configure default version strings
set(_courierx_default_version "0" "0" "1")
set(_courierx_release_candidate 0)
set(_courierx_beta 0)

# Add common module directories to default search path
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/common")

include(versionconfig)
include(buildnumber)
include(dependency_common)
include(osconfig)
#include(ccache)

# Enable default inclusion of targets' source and binary directory
set(CMAKE_INCLUDE_CURRENT_DIR TRUE)