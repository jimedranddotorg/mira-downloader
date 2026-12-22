qt_add_library(mira_core STATIC
    models/Models.h
    models/Models.cpp
    settings/PreferenceKeys.h
    settings/SettingsStore.h
    settings/SettingsStore.cpp
    util/UrlUtil.h
    util/UrlUtil.cpp
    util/FormatUtil.h
    util/FormatUtil.cpp
    util/AnsiStripper.h
    util/AnsiStripper.cpp
    database/DatabaseManager.h
    database/DatabaseManager.cpp
    command/YTDLPCommandBuilder.h
    command/YTDLPCommandBuilder.cpp
)

add_library(Mira::Core ALIAS mira_core)

target_include_directories(mira_core
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/.."
)

target_link_libraries(mira_core
    PUBLIC
        Qt6::Core
        Qt6::Sql
)

if(MIRA_JSON_BACKEND STREQUAL "nlohmann")
    target_compile_definitions(mira_core PUBLIC MIRA_JSON_BACKEND_NLOHMANN=1)
    target_link_libraries(mira_core PUBLIC nlohmann_json::nlohmann_json)
else()
    target_compile_definitions(mira_core PUBLIC MIRA_JSON_BACKEND_QT=1)
endif()

mira_set_warnings(mira_core)
