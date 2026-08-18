cmake_minimum_required(VERSION 3.21)

project(tests VERSION 0.1 LANGUAGES CXX)

enable_testing()

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Test Widgets Network NetworkAuth Sql)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(CoreTest
    certs.qrc
    tst_imap-client.cpp
)

add_test(NAME ImapClientTest COMMAND ImapClientTest)

set_target_properties(
    CoreTest PROPERTIES
    MACOSX_BUNDLE FALSE
    WIN32_EXECUTABLE FALSE
)

target_link_libraries(
    CoreTest PRIVATE
    Qt6::Test
    Qt6::Widgets
    Qt6::Network
    Qt6::NetworkAuth
    Qt6::Sql
    COURIERX::libcourierx
)
