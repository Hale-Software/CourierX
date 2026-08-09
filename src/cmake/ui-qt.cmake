find_package(Qt6 REQUIRED COMPONENTS Widgets Network NetworkAuth Sql)

target_link_libraries(
        courierx PRIVATE
        Qt6::Widgets
        Qt6::Network
        Qt6::NetworkAuth
        Qt6::Sql
)

set_target_properties(
        courierx
        PROPERTIES AUTOMOC ON
                   AUTOUIC ON
                   AUTORCC ON
                   AUTOGEN_PARALLEL AUTO
                   AUTOUIC_SEARCH_PATHS forms
)

set_property(TARGET courierx APPEND PROPERTY AUTOUIC_SEARCH_PATHS forms)

target_sources(
        courierx
        PRIVATE
        forms/courierx.qrc
        forms/LoginDialog.ui
        forms/MainWindow.ui
)
