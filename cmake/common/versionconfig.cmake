# CourierX CMake common version helper module

include_guard(GLOBAL)

set(_courierx_version ${_courierx_default_version})
set(_courierx_version_canonical ${_courierx_default_version})

# Attempt to automatically discover expected CourierX version
if(NOT DEFINED COURIERX_VERSION_OVERRIDE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git")
    execute_process(
            COMMAND git describe --always --tags --dirty=-modified
            OUTPUT_VARIABLE _courierx_version
            ERROR_VARIABLE _git_describe_err
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            RESULT_VARIABLE _courierx_version_result
            OUTPUT_STRIP_TRAILING_WHITESPACE
    )

    if(_git_describe_err)
        message(FATAL_ERROR "Could not fetch CourierX version tag from git.\n" ${_git_describe_err})
    endif()

    if(_courierx_version_result EQUAL 0)
        string(REGEX REPLACE "([0-9]+)\\.([0-9]+)\\.([0-9]+).*" "\\1;\\2;\\3" _courierx_version_canonical ${_courierx_version})
    endif()
elseif(DEFINED COURIERX_VERSION_OVERRIDE)
    if(COURIERX_VERSION_OVERRIDE MATCHES "([0-9]+)\\.([0-9]+)\\.([0-9]+).*")
        string(
                REGEX REPLACE
                "([0-9]+)\\.([0-9]+)\\.([0-9]+).*"
                "\\1;\\2;\\3"
                _courierx_version_canonical
                ${COURIERX_VERSION_OVERRIDE}
        )
        set(_courierx_version ${COURIERX_VERSION_OVERRIDE})
    else()
        message(FATAL_ERROR "Invalid version supplied - must be <MAJOR>.<MINOR>.<PATCH>[-(rc|beta)<NUMBER>].")
    endif()
endif()

# Set beta/rc versions if suffix included in version string
if(_courierx_version MATCHES "[0-9]+\\.[0-9]+\\.[0-9]+-rc[0-9]+")
    string(REGEX REPLACE "[0-9]+\\.[0-9]+\\.[0-9]+-rc([0-9]+).*$" "\\1" _courierx_release_candidate ${_courierx_version})
elseif(_courierx_version MATCHES "[0-9]+\\.[0-9]+\\.[0-9]+-beta[0-9]+")
    string(REGEX REPLACE "[0-9]+\\.[0-9]+\\.[0-9]+-beta([0-9]+).*$" "\\1" _courierx_beta ${_courierx_version})
endif()

list(GET _courierx_version_canonical 0 COURIERX_VERSION_MAJOR)
list(GET _courierx_version_canonical 1 COURIERX_VERSION_MINOR)
list(GET _courierx_version_canonical 2 COURIERX_VERSION_PATCH)

set(COURIERX_RELEASE_CANDIDATE ${_courierx_release_candidate})
set(COURIERX_BETA ${_courierx_beta})

string(REPLACE ";" "." COURIERX_VERSION_CANONICAL "${_courierx_version_canonical}")
string(REPLACE ";" "." COURIERX_VERSION "${_courierx_version}")

if(COURIERX_RELEASE_CANDIDATE GREATER 0)
    message(
            AUTHOR_WARNING
            "******************************************************************************\n"
            "  + CourierX - Release candidate detected, COURIERX_VERSION is now: ${COURIERX_VERSION}\n"
            "******************************************************************************"
    )
elseif(COURIERX_BETA GREATER 0)
    message(
            AUTHOR_WARNING
            "******************************************************************************\n"
            "  + CourierX - Beta detected, COURIERX_VERSION is now: ${COURIERX_VERSION}\n"
            "******************************************************************************"
    )
endif()

unset(_courierx_default_version)
unset(_courierx_version)
unset(_courierx_version_canonical)
unset(_courierx_release_candidate)
unset(_courierx_beta)
unset(_courierx_version_result)