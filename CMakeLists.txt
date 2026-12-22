cmake_minimum_required(VERSION 3.24)

project(mira-downloader
    VERSION 0.1.0
    DESCRIPTION "Mira Downloader — Desktop video/audio downloader powered by yt-dlp"
    LANGUAGES CXX
)

# Rolling release version: yymmdd-<6-char commit>
find_package(Git QUIET)
set(MIRA_ROLLING_VERSION "")
if(GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" log -1 --format=%cd-%h --date=format:%y%m%d --abbrev=6
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        OUTPUT_VARIABLE _mira_git_ver
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    if(_mira_git_ver)
        string(REGEX REPLACE "^([0-9]{6}-[0-9a-f]{6}).*$" "\\1" MIRA_ROLLING_VERSION "${_mira_git_ver}")
    endif()
endif()
if(NOT MIRA_ROLLING_VERSION)
    string(TIMESTAMP _mira_today "%y%m%d" UTC)
    set(MIRA_ROLLING_VERSION "${_mira_today}-000000")
endif()
add_compile_definitions(MIRA_ROLLING_VERSION="${MIRA_ROLLING_VERSION}")
message(STATUS "Mira Downloader rolling version: ${MIRA_ROLLING_VERSION}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTORCC ON)

option(MIRA_BUILD_TESTS "Build Qt Test unit tests" ON)
option(MIRA_BUILD_QML_CARDS "Enable embedded QML card views via QQuickWidget" ON)
set(MIRA_HTTP_BACKEND "qt" CACHE STRING "HTTP backend: qt or curl")
set_property(CACHE MIRA_HTTP_BACKEND PROPERTY STRINGS qt curl)
set(MIRA_JSON_BACKEND "qt" CACHE STRING "JSON backend: qt or nlohmann")
set_property(CACHE MIRA_JSON_BACKEND PROPERTY STRINGS qt nlohmann)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(CompilerWarnings)
include(Dependencies)

qt_standard_project_setup()
if(COMMAND qt_policy)
    qt_policy(SET QTP0001 NEW)
    qt_policy(SET QTP0004 NEW)
endif()

add_subdirectory(src/core)
add_subdirectory(src/platform)
add_subdirectory(src/ui)

if(MIRA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

include(Packaging)
