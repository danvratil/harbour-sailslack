cmake_minimum_required(VERSION 3.16)

project(harbour-sailslack VERSION 0.3.1 LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(FindPkgConfig)

# Kirigami uses Qt 6, Silica stays on Qt 5
if(FLAVOR STREQUAL "kirigami")
    set(QT_MAJOR 6)
else()
    set(QT_MAJOR 5)
endif()

if(NOT DEFINED FLAVOR)
    message(FATAL_ERROR "Please specify the platform using -DFLAVOR=platform as a CMake option. Supported platforms: silica, kirigami, uuitk.")
elseif(FLAVOR STREQUAL "silica")
    add_definitions(-DMER_EDITION_SAILFISH)
    pkg_search_module(SAILFISH sailfishapp REQUIRED)
    pkg_search_module(NEMONOTIFICATIONS nemonotifications-qt5 REQUIRED)
    pkg_search_module(CONNMAN connman-qt5 REQUIRED)
    pkg_search_module(QT5EMBEDWIDGET qt5embedwidget REQUIRED)
elseif(FLAVOR STREQUAL "kirigami")
    # Flatpak wants this name for the desktop file, the icons, the metainfo and the D-Bus service
    set(APP_ID "io.github.danvratil.harbour-sailslack")
    add_definitions(-DAPP_ID="${APP_ID}")
    add_definitions(-DTRANSLATION_FOLDER="${CMAKE_INSTALL_FULL_DATAROOTDIR}/harbour-sailslack/translations")
elseif(FLAVOR STREQUAL "uuitk")
    # A click package runs in its own folder
    add_definitions(-DTRANSLATION_FOLDER="./share/harbour-sailslack/translations")
    set(CLICK_NAME "io.github.danvratil.harbour-sailslack")
    add_definitions(-DUUITK_EDITION -DCLICK_NAME="${CLICK_NAME}")
    add_subdirectory(click)
else()
    message(FATAL_ERROR "Unsupported platform '${FLAVOR}'. Supported platforms: silica, kirigami, uuitk.")
endif()

find_package(Qt${QT_MAJOR} COMPONENTS Core Gui Network Qml Quick DBus WebSockets Concurrent LinguistTools REQUIRED)
if(NOT FLAVOR STREQUAL "silica")
    find_package(Qt${QT_MAJOR} COMPONENTS Widgets REQUIRED)
endif()

# The Slack application id and secret, see README.md
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/slack.conf")
    message(FATAL_ERROR "No slack.conf with slack_client_id and slack_client_secret")
endif()
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/slack.conf" SLACK_CLIENT_ID REGEX "^slack_client_id=")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/slack.conf" SLACK_CLIENT_SECRET REGEX "^slack_client_secret=")
string(REPLACE "slack_client_id=" "" SLACK_CLIENT_ID "${SLACK_CLIENT_ID}")
string(REPLACE "slack_client_secret=" "" SLACK_CLIENT_SECRET "${SLACK_CLIENT_SECRET}")
if(SLACK_CLIENT_ID STREQUAL "")
    message(FATAL_ERROR "No client id defined")
endif()
if(SLACK_CLIENT_SECRET STREQUAL "")
    message(FATAL_ERROR "No client secret defined")
endif()

set(SOURCES
    src/authserver.cpp
    src/slackclient.cpp
    src/networkaccessmanagerfactory.cpp
    src/networkaccessmanager.cpp
    src/slackstream.cpp
    src/storage.cpp
    src/messageformatter.cpp
    src/notificationlistener.cpp
    src/filemodel.cpp
    src/slackauthenticator.cpp
    src/requestutils.cpp
    src/slackclientconfig.cpp
    src/slackconfig.cpp
    src/teamsmodel.cpp
    src/qmlsetup.cpp
)

set(HEADERS
    src/authserver.h
    src/slackclient.h
    src/networkaccessmanagerfactory.h
    src/networkaccessmanager.h
    src/slackstream.h
    src/storage.h
    src/messageformatter.h
    src/notificationlistener.h
    src/filemodel.h
    src/slackauthenticator.h
    src/requestutils.h
    src/slackclientconfig.h
    src/slackconfig.h
    src/teamsmodel.h
    src/qmlsetup.h
)

if(QT_MAJOR EQUAL 6)
    qt6_add_dbus_adaptor(SOURCES src/harbour.sailslack.xml
        notificationlistener.h NotificationListener sailslack_adaptor SailslackAdaptor)
else()
    qt5_add_dbus_adaptor(SOURCES src/harbour.sailslack.xml
        notificationlistener.h NotificationListener sailslack_adaptor SailslackAdaptor)
    # Qt 5.6 runs moc on the header itself, but lets AUTOMOC do it again
    set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/sailslack_adaptor.h PROPERTIES SKIP_AUTOMOC TRUE)
endif()

set(RESOURCES
    qml.qrc
    platform-${FLAVOR}.qrc
)
if(FLAVOR STREQUAL "uuitk")
    # qtquickcontrols2.conf selects the Suru style, UrlOpener.qml gets the URL of a tapped notification
    list(APPEND RESOURCES click/click.qrc)
endif()

file(GLOB TS_FILES translations/*.ts)
if(QT_MAJOR EQUAL 6)
    qt6_add_translation(QM_FILES ${TS_FILES})
else()
    qt5_add_translation(QM_FILES ${TS_FILES})
endif()

# Everything but main(), so the tests can use it too
add_library(sailslack-core STATIC
    ${SOURCES}
    ${HEADERS}
    data.qrc
)

target_compile_definitions(sailslack-core PUBLIC
    APP_VERSION="${PROJECT_VERSION}"
    SLACK_CLIENT_ID="${SLACK_CLIENT_ID}"
    SLACK_CLIENT_SECRET="${SLACK_CLIENT_SECRET}"
)

target_include_directories(sailslack-core PUBLIC
    src
    ${SAILFISH_INCLUDE_DIRS}
    ${NEMONOTIFICATIONS_INCLUDE_DIRS}
    ${CONNMAN_INCLUDE_DIRS}
)

target_link_libraries(sailslack-core PUBLIC
    Qt${QT_MAJOR}::Core Qt${QT_MAJOR}::Gui Qt${QT_MAJOR}::Network Qt${QT_MAJOR}::Qml Qt${QT_MAJOR}::Quick
    Qt${QT_MAJOR}::DBus Qt${QT_MAJOR}::WebSockets Qt${QT_MAJOR}::Concurrent
    ${SAILFISH_LDFLAGS}
    ${NEMONOTIFICATIONS_LDFLAGS}
    ${CONNMAN_LDFLAGS}
    ${QT5EMBEDWIDGET_LDFLAGS}
)

if(NOT FLAVOR STREQUAL "silica")
    target_link_libraries(sailslack-core PUBLIC Qt${QT_MAJOR}::Widgets)
endif()

add_executable(harbour-sailslack
    src/harbour-sailslack.cpp
    ${RESOURCES}
    ${QM_FILES}
)

target_compile_definitions(harbour-sailslack PRIVATE
    $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
)

target_link_libraries(harbour-sailslack PRIVATE sailslack-core)

install(TARGETS harbour-sailslack RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(FILES ${QM_FILES} DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/harbour-sailslack/translations)

if(FLAVOR STREQUAL "silica")
    install(FILES harbour-sailslack.desktop DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
endif()

if(FLAVOR STREQUAL "kirigami")
    install(FILES kirigami/${APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
    install(FILES kirigami/${APP_ID}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/metainfo)
    install(FILES icons/svg/harbour-sailslack.svg
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps RENAME ${APP_ID}.svg)
    foreach(SIZE 128x128 256x256)
        install(FILES icons/${SIZE}/harbour-sailslack.png
            DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/${SIZE}/apps RENAME ${APP_ID}.png)
    endforeach()
else()
    foreach(SIZE 86x86 108x108 128x128 256x256)
        install(FILES icons/${SIZE}/harbour-sailslack.png
            DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/${SIZE}/apps)
    endforeach()
endif()

# Unit tests and a test that opens the pages; they need QQmlApplicationEngine, so not on Sailfish OS
option(BUILD_TESTING "Build the tests" OFF)
if(BUILD_TESTING AND NOT FLAVOR STREQUAL "silica")
    enable_testing()
    add_subdirectory(tests)
endif()
