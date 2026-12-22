set(_mira_qt_components
    Core
    Gui
    Widgets
    Network
    Sql
)

if(MIRA_BUILD_QML_CARDS)
    list(APPEND _mira_qt_components Qml Quick QuickWidgets)
endif()

if(MIRA_BUILD_TESTS)
    list(APPEND _mira_qt_components Test)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS ${_mira_qt_components})
find_package(Qt6 6.5 QUIET COMPONENTS LinguistTools)

if(MIRA_HTTP_BACKEND STREQUAL "curl")
    find_package(CURL REQUIRED)
elseif(NOT MIRA_HTTP_BACKEND STREQUAL "qt")
    message(FATAL_ERROR "Invalid MIRA_HTTP_BACKEND='${MIRA_HTTP_BACKEND}'. Expected 'qt' or 'curl'.")
endif()

if(MIRA_JSON_BACKEND STREQUAL "nlohmann")
    find_package(nlohmann_json 3.11 REQUIRED)
elseif(NOT MIRA_JSON_BACKEND STREQUAL "qt")
    message(FATAL_ERROR "Invalid MIRA_JSON_BACKEND='${MIRA_JSON_BACKEND}'. Expected 'qt' or 'nlohmann'.")
endif()
