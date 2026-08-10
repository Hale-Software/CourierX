# CourierX CMake common project dependency module

include_guard(GLOBAL)

include(FetchContent)
set(FETCHCONTENT_QUIET ON)

# QtKeychain
FetchContent_Declare(
    Qt6Keychain
    GIT_REPOSITORY https://github.com/frankosterfeld/qtkeychain.git
    GIT_TAG 0.17.0
)

FetchContent_MakeAvailable(Qt6Keychain)
