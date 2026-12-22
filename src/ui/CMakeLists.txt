qt_add_executable(mira-downloader
    ../main.cpp
    MainWindow.h
    MainWindow.cpp
    theme/ThemeManager.h
    theme/ThemeManager.cpp
    dialogs/AboutDialog.h
    dialogs/AboutDialog.cpp
    dialogs/DownloadCardDialog.h
    dialogs/DownloadCardDialog.cpp
    screens/CommandTemplatesScreen.h
    screens/CommandTemplatesScreen.cpp
    screens/CookiesScreen.h
    screens/CookiesScreen.cpp
    screens/ObserveSourcesScreen.h
    screens/ObserveSourcesScreen.cpp
    screens/TerminalScreen.h
    screens/TerminalScreen.cpp
)

set_target_properties(mira-downloader PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)

if(MIRA_BUILD_QML_CARDS)
    qt_add_qml_module(mira-downloader
        URI Mira.Cards
        VERSION 1.0
        QML_FILES
            qml/DownloadCard.qml
    )
    target_compile_definitions(mira-downloader PRIVATE MIRA_HAS_QML_CARDS=1)
    target_link_libraries(mira-downloader PRIVATE Qt6::Qml Qt6::Quick Qt6::QuickWidgets)
endif()

if(Qt6LinguistTools_FOUND)
    qt_add_translations(mira-downloader
        TS_FILES
            "${CMAKE_SOURCE_DIR}/translations/mira_en.ts"
    )
endif()

target_include_directories(mira-downloader
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/.."
)

target_link_libraries(mira-downloader
    PRIVATE
        Mira::Core
        Mira::Platform
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
)

mira_set_warnings(mira-downloader)

install(TARGETS mira-downloader
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(UNIX AND NOT APPLE)
    install(FILES "${CMAKE_SOURCE_DIR}/packaging/linux/mira-downloader.desktop"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
    )
    install(FILES "${CMAKE_SOURCE_DIR}/packaging/linux/mira-downloader.svg"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
    )
endif()
