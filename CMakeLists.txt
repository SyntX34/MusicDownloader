cmake_minimum_required(VERSION 3.16)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/version.txt" APP_VERSION_RAW)
string(STRIP "${APP_VERSION_RAW}" APP_VERSION)

project(MusicDownloader VERSION ${APP_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_CLI "Build the command-line interface (musicdl)" ON)
option(BUILD_GUI "Build the Qt desktop GUI (musicdl-gui)" ON)
option(BUILD_EXAMPLES "Build C++ API usage examples" OFF)

find_package(Threads REQUIRED)

add_library(musicdl_core STATIC
    src/core/process.cpp
    src/core/settings.cpp
    src/core/history.cpp
    src/core/dependencies.cpp
    src/core/network.cpp
    src/core/warp.cpp
    src/core/downloader.cpp
    src/core/system.cpp
    src/core/process_monitor.cpp
    src/core/benchmark.cpp
)

target_include_directories(musicdl_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(musicdl_core PUBLIC
    MUSICDL_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(musicdl_core PUBLIC Threads::Threads)

if(WIN32)
    target_compile_definitions(musicdl_core PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(musicdl_core PRIVATE winhttp shell32 credui ole32 advapi32 psapi)
else()
    find_package(CURL QUIET)
    if(CURL_FOUND)
        target_compile_definitions(musicdl_core PRIVATE MUSICDL_HAS_LIBCURL=1)
        target_link_libraries(musicdl_core PRIVATE CURL::libcurl)
    endif()
endif()

if(MSVC)
    target_compile_options(musicdl_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(musicdl_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_CLI)
    set(CLI_SOURCES
        src/cli/main.cpp
        src/cli/menu.cpp
    )
    if(WIN32)
        list(APPEND CLI_SOURCES resources/app.rc)
    endif()
    add_executable(musicdl ${CLI_SOURCES})
    target_link_libraries(musicdl PRIVATE musicdl_core)
    if(WIN32)
        target_compile_definitions(musicdl PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    endif()
    install(TARGETS musicdl RUNTIME DESTINATION bin)
endif()

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_GUI)
    find_package(Qt6 COMPONENTS Widgets Gui Core QUIET)
    if(Qt6_FOUND)
        set(QT_MAJOR 6)
        message(STATUS "Building MusicDownloader GUI with Qt 6")
    else()
        find_package(Qt5 COMPONENTS Widgets Gui Core QUIET)
        if(Qt5_FOUND)
            set(QT_MAJOR 5)
            message(STATUS "Building MusicDownloader GUI with Qt 5 (compatible with 32-bit targets)")
        else()
            message(FATAL_ERROR "Qt6 or Qt5 Widgets not found. Set -DBUILD_GUI=OFF for a CLI-only build.")
        endif()
    endif()

    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)

    set(GUI_SOURCES
        src/gui/main.cpp
        src/gui/mainwindow.cpp
        src/gui/mainwindow.hpp
        src/gui/metricgraph.cpp
        src/gui/metricgraph.hpp
        src/gui/theme.cpp
        src/gui/theme.hpp
        resources/resources.qrc
    )

    if(WIN32)
        add_executable(musicdl-gui WIN32 ${GUI_SOURCES} resources/app.rc)
    elseif(APPLE)
        add_executable(musicdl-gui MACOSX_BUNDLE ${GUI_SOURCES})
        set_target_properties(musicdl-gui PROPERTIES
            MACOSX_BUNDLE_BUNDLE_NAME "MusicDownloader"
            MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        )
    else()
        add_executable(musicdl-gui ${GUI_SOURCES})
    endif()

    target_link_libraries(musicdl-gui PRIVATE
        musicdl_core
        Qt${QT_MAJOR}::Core
        Qt${QT_MAJOR}::Gui
        Qt${QT_MAJOR}::Widgets
    )

    install(TARGETS musicdl-gui
        RUNTIME DESTINATION bin
        BUNDLE DESTINATION .
    )
endif()

install(FILES README.md LICENSE DESTINATION .)

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_BINARY_DIR}/LICENSE.txt" COPYONLY)
set(CPACK_PACKAGE_NAME "MusicDownloader")
set(CPACK_PACKAGE_VENDOR "SyntX34")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Cross-Platform Audio Downloader by SyntX34")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_BINARY_DIR}/LICENSE.txt")
set(CPACK_WIX_UPGRADE_GUID "8D6B4A2E-7C51-4F8B-9C1A-3E5D8A9F1034")
set(CPACK_WIX_PRODUCT_ICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/app_icon.ico")
include(CPack)
