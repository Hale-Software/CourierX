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
        courierx PRIVATE
        forms/courierx.qrc
        forms/AboutDialog.ui
        forms/AccountsSettings.ui
        forms/AddAccountDialog.ui
        forms/AdvancedSettings.ui
        forms/CalendarSettings.ui
        forms/CalendarView.ui
        forms/ContactsSettings.ui
        forms/ContactView.ui
        forms/DataFilesSettings.ui
        forms/EmailView.ui
        forms/ErrorDialog.ui
        forms/FeedbackDialog.ui
        forms/GeneralSettings.ui
        forms/HelpDialog.ui
        forms/LoginDialog.ui
        forms/LogUploadDialog.ui
        forms/LogViewerDialog.ui
        forms/MailSettings.ui
        forms/MainSideBar.ui
        forms/MainToolBar.ui
        forms/MainWindow.ui
        forms/MessageView.ui
        forms/ReleaseNotesDialog.ui
        forms/SettingsDialog.ui
        forms/SettingsView.ui
        forms/StatusBar.ui
        forms/TitleBar.ui
        forms/UpdateDialog.ui
)
