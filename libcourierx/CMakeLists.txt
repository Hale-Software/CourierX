cmake_minimum_required(VERSION 3.16)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network NetworkAuth Sql)

add_library(libcourierx STATIC)
add_library(COURIERX::libcourierx ALIAS libcourierx)

configure_file(libcourierx/config.h.in libcourierx/config.h)

# root directory
target_sources(
    libcourierx
    PUBLIC
    libcourierx/enums.h
    libcourierx/helpers.h
    libcourierx/libcourierx.h
    libcourierx/logger.h

    PRIVATE
    libcourierx/constants.h
    libcourierx/helpers.cpp
    libcourierx/libcourierx.cpp
    libcourierx/logger.cpp
    libcourierx/logger-categories.cpp
    libcourierx/logger-categories.h
)

# clients directory
target_sources(
    libcourierx
    PUBLIC
    libcourierx/clients/cal-dav-client.h
    libcourierx/clients/card-dav-client.h
    libcourierx/clients/google-oauth-client.h
    libcourierx/clients/imap-client.h
    libcourierx/clients/smtp-client.h

    PRIVATE
    libcourierx/clients/cal-dav-client.cpp
    libcourierx/clients/card-dav-client.cpp
    libcourierx/clients/google-oauth-client.cpp
    libcourierx/clients/imap-client.cpp
    libcourierx/clients/smtp-client.cpp
)

# exceptions directory
target_sources(
    libcourierx
    PUBLIC
    libcourierx/exceptions/error-service.h
    libcourierx/exceptions/error-types.h
)

# io directory
target_sources(
    libcourierx
    PUBLIC
    libcourierx/io/account-manager.h
    libcourierx/io/database-manager.h

    PRIVATE
    libcourierx/io/account-manager.cpp
    libcourierx/io/database-manager.cpp
)

# models directory
target_sources(
    libcourierx
    PUBLIC
    libcourierx/models/account.h
    libcourierx/models/calendar-event.h
    libcourierx/models/calendar-event-model.h
    libcourierx/models/contact-card.h
    libcourierx/models/contact-model.h
    libcourierx/models/desktop-notification.h
    libcourierx/models/email-list-model.h
    libcourierx/models/email-message.h
    libcourierx/models/email-record.h
    libcourierx/models/log-message.h
    libcourierx/models/mail-list-model.h
    libcourierx/models/mail-provider.h
    libcourierx/models/mime-part.h

    PRIVATE
    libcourierx/models/calendar-event-model.cpp
    libcourierx/models/contact-model.cpp
    libcourierx/models/email-list-model.cpp
    libcourierx/models/mail-list-model.cpp
)

# parsers directory
target_sources(
    libcourierx
    PUBLIC
    libcourierx/parsers/icalendar-parser.h
    libcourierx/parsers/mime-parser.h
    libcourierx/parsers/vcard-parser.h

    PRIVATE
    libcourierx/parsers/icalendar-parser.cpp
    libcourierx/parsers/mime-parser.cpp
    libcourierx/parsers/vcard-parser.cpp
)

# util directory
target_sources(
    libcourierx
    PUBLIC
    libcourierx/util/crash-reporter.h
    libcourierx/util/credential-store.h
    libcourierx/util/dav-common.h
    libcourierx/util/dav-xml.h
    libcourierx/util/oauth-utils.h
    libcourierx/util/single-instance-controller.h

    PRIVATE
    libcourierx/util/crash-reporter.cpp
    libcourierx/util/credential-store.cpp
    libcourierx/util/single-instance-controller.cpp
)

target_link_libraries(
    libcourierx PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::NetworkAuth
    Qt6::Sql
    qt6keychain
)

if (OS_WINDOWS)
    target_sources(
        libcourierx
        PUBLIC
        libcourierx/platform/platform.h
        libcourierx/platform/windows/crash-handler.h

        PRIVATE
        libcourierx/platform/platform-windows.cpp
        libcourierx/platform/windows/crash-handler.cpp
    )

    target_link_libraries(libcourierx PRIVATE dbghelp ole32 oleaut32 wbemuuid)
elseif (OS_MACOS)
    target_sources(
        libcourierx
        PUBLIC
        libcourierx/platform/platform.h
        libcourierx/platform/macos/crash-handler.h

        PRIVATE
        libcourierx/platform/platform-macos.cpp
        libcourierx/platform/macos/crash-handler.cpp
    )
elseif (OS_LINUX)
    target_sources(
        libcourierx
        PUBLIC
        libcourierx/platform/platform.h
        libcourierx/platform/linux/crash-handler.h

        PRIVATE
        libcourierx/platform/platform-linux.cpp
        libcourierx/platform/linux/crash-handler.cpp
    )
else ()
    message(WARNING "LibCourierX: Cannot determine OS type for platform specific function linking.")
endif ()

target_include_directories(libcourierx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
