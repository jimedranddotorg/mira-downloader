qt_add_library(mira_platform STATIC
    BinaryManager.h
    BinaryManager.cpp
    DownloadManager.h
    DownloadManager.cpp
    Logger.h
    Logger.cpp
    HttpClient.h
    HttpClient.cpp
    TerminalExecutor.h
    TerminalExecutor.cpp
    ObserveScheduler.h
    ObserveScheduler.cpp
    UpdateChecker.h
    UpdateChecker.cpp
    MetadataFetcher.h
    MetadataFetcher.cpp
    LyricsFetcher.h
    LyricsFetcher.cpp
)

add_library(Mira::Platform ALIAS mira_platform)

target_include_directories(mira_platform
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/.."
)

target_link_libraries(mira_platform
    PUBLIC
        Mira::Core
        Qt6::Core
        Qt6::Network
)

if(MIRA_HTTP_BACKEND STREQUAL "curl")
    target_compile_definitions(mira_platform PUBLIC MIRA_HTTP_BACKEND_CURL=1)
    target_link_libraries(mira_platform PUBLIC CURL::libcurl)
else()
    target_compile_definitions(mira_platform PUBLIC MIRA_HTTP_BACKEND_QT=1)
endif()

mira_set_warnings(mira_platform)
