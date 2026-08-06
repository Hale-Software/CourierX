include_guard(GLOBAL)

function(courierx_deployer courierx_target)
    get_target_property(target_sources ${courierx_target} SOURCES)
    set(target_cpp_sources ${target_sources})
    set(target_hpp_sources ${target_sources})
    set(target_qt_sources ${target_sources})
    list(FILTER target_cpp_sources INCLUDE REGEX ".+\\.(cpp|mm|c|m)")
    list(SORT target_cpp_sources COMPARE NATURAL CASE SENSITIVE ORDER ASCENDING)
    list(FILTER target_hpp_sources INCLUDE REGEX ".+\\.(hpp|h)")
    list(SORT target_hpp_sources COMPARE NATURAL CASE SENSITIVE ORDER ASCENDING)
    list(FILTER target_qt_sources INCLUDE REGEX ".+\\.(ui|qrc)")
    list(SORT target_qt_sources COMPARE NATURAL CASE SENSITIVE ORDER ASCENDING)
    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Source Files" FILES ${target_cpp_sources})
    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Header Files" FILES ${target_hpp_sources})
    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Qt Files" FILES ${target_qt_sources})

    set_target_properties(${courierx_target} PROPERTIES FOLDER src OUTPUT_NAME "$<IF:$<PLATFORM_ID:Windows>,courierx64,courierx>")

    install(TARGETS ${courierx_target}
            BUNDLE DESTINATION .
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    if(WIN32)
        qt_generate_deploy_app_script(
                TARGET ${courierx_target}
                OUTPUT_SCRIPT deploy_script
                NO_UNSUPPORTED_PLATFORM_ERROR
        )
        install(SCRIPT ${deploy_script})
    endif()

    # ==============================================================================
    # 2. CPack Global Configuration
    # ==============================================================================
    set(CPACK_PACKAGE_NAME "${COURIERX_PRODUCT_NAME}")
    set(CPACK_PACKAGE_VENDOR "${COURIERX_COMPANY_NAME}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${COURIERX_COMMENTS}")
    set(CPACK_PACKAGE_VERSION_MAJOR ${COURIERX_VERSION_MAJOR})
    set(CPACK_PACKAGE_VERSION_MINOR ${COURIERX_VERSION_MINOR})
    set(CPACK_PACKAGE_VERSION_PATCH ${COURIERX_VERSION_PATCH})
    set(CPACK_PACKAGE_CONTACT "${COURIERX_WEBSITE}")

    # ==============================================================================
    # 3. Platform-Specific Installer Configurations
    # ==============================================================================
    if(CMAKE_SYSTEM_NAME MATCHES "Windows")
        # WINDOWS: Generate an NSIS Setup Wizard (.exe)
        set(CPACK_GENERATOR "NSIS")
        set(CPACK_NSIS_MUI_ICON "${CMAKE_BINARY_DIR}/src/assets/icons/courierx.ico")
        set(CPACK_NSIS_INSTDIR_REGKEY "Software\\\\CourierX")
        set(CPACK_NSIS_DISPLAY_NAME "CourierX")
        set(CPACK_NSIS_CREATE_ICONS_EXTRA "CreateShortCut \\\"$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\CourierX.lnk\\\" \\\"$INSTDIR\\\\bin\\\\courierx64.exe\\\"")

    elseif(CMAKE_SYSTEM_NAME MATCHES "Darwin")
        # macOS: Generate a Drag-and-Drop Disk Image (.dmg)
        set(CPACK_GENERATOR "DragNDrop")
        set(CPACK_DMG_FORMAT "UDBZ")
        set(CPACK_DMG_VOLUME_NAME "CourierX")
        # Optional: Add a custom background image showing the "Drag to Applications" arrow
        # set(CPACK_DMG_BACKGROUND_IMAGE "${CMAKE_CURRENT_SOURCE_DIR}/assets/dmg_bg.png")

    elseif(CMAKE_SYSTEM_NAME MATCHES "Linux")
        # LINUX: Generate both Debian (.deb) and RPM (.rpm) packages
        set(CPACK_GENERATOR "DEB;RPM")
        set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${CPACK_PACKAGE_VENDOR} <${CPACK_PACKAGE_CONTACT}>")

        # Define dependencies so the OS package manager automatically installs them
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6core6a, libqt6gui6, libavcodec, libavformat, libavutil, libswscale")
        set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtbase, ffmpeg-libs")

        # Standard installation directory for Linux
        set(CPACK_PACKAGING_INSTALL_PREFIX "/opt/courierx")
    endif()

    # ==============================================================================
    # 4. Include CPack (CRITICAL: MUST BE THE LAST LINE)
    # ==============================================================================
    include(CPack)
endfunction()

function(courierx_deploy courierx_target)
    include(TargetArch)
    target_architecture(TARGET_ARCH)
    get_target_property(target_sources ${courierx_target} SOURCES)
    set(target_cpp_sources ${target_sources})
    set(target_hpp_sources ${target_sources})
    set(target_qt_sources ${target_sources})
    list(FILTER target_cpp_sources INCLUDE REGEX ".+\\.(cpp|mm|c|m)")
    list(SORT target_cpp_sources COMPARE NATURAL CASE SENSITIVE ORDER ASCENDING)
    list(FILTER target_hpp_sources INCLUDE REGEX ".+\\.(hpp|h)")
    list(SORT target_hpp_sources COMPARE NATURAL CASE SENSITIVE ORDER ASCENDING)
    list(FILTER target_qt_sources INCLUDE REGEX ".+\\.(ui|qrc)")
    list(SORT target_qt_sources COMPARE NATURAL CASE SENSITIVE ORDER ASCENDING)
    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Source Files" FILES ${target_cpp_sources})
    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Header Files" FILES ${target_hpp_sources})
    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Qt Files" FILES ${target_qt_sources})

    set_target_properties(${courierx_target} PROPERTIES FOLDER src OUTPUT_NAME "$<IF:$<PLATFORM_ID:Windows>,courierx64,courierx>")

    install(TARGETS ${courierx_target}
            BUNDLE DESTINATION .
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    if(WIN32)
        qt_generate_deploy_app_script(
                TARGET ${courierx_target}
                OUTPUT_SCRIPT deploy_script
                NO_UNSUPPORTED_PLATFORM_ERROR
        )
        install(SCRIPT ${deploy_script})
    endif()

    set(CPACK_PACKAGE_NAME "${COURIERX_PRODUCT_NAME}")
    set(CPACK_PACKAGE_VENDOR "${COURIERX_COMPANY_NAME}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${COURIERX_COMMENTS}")
    set(CPACK_PACKAGE_VERSION_MAJOR ${COURIERX_VERSION_MAJOR})
    set(CPACK_PACKAGE_VERSION_MINOR ${COURIERX_VERSION_MINOR})
    set(CPACK_PACKAGE_VERSION_PATCH ${COURIERX_VERSION_PATCH})
    set(CPACK_PACKAGE_CONTACT "${COURIERX_WEBSITE}")
    set(CPACK_PACKAGE_FILE_NAME "courierx-${COURIERX_VERSION_CANONICAL}-windows-${TARGET_ARCH}")
    set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY FALSE)
    set(CPACK_GENERATOR ZIP)

    include(CPack)
endfunction()
