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

if(NOT DEFINED FLAVOR)
    message(FATAL_ERROR "Please specify the platform using -DFLAVOR=platform as a CMake option. Supported platforms: silica.")
elseif(FLAVOR STREQUAL "silica")
    add_definitions(-DMER_EDITION_SAILFISH)
    pkg_search_module(SAILFISH sailfishapp REQUIRED)
    pkg_search_module(NEMONOTIFICATIONS nemonotifications-qt5 REQUIRED)
    pkg_search_module(CONNMAN connman-qt5 REQUIRED)
    pkg_search_module(QT5EMBEDWIDGET qt5embedwidget REQUIRED)
elseif(FLAVOR STREQUAL "kirigami" OR FLAVOR STREQUAL "uuitk")
    message(FATAL_ERROR "The platform '${FLAVOR}' is not ported yet. Supported platforms: silica.")
else()
    message(FATAL_ERROR "Unsupported platform '${FLAVOR}'. Supported platforms: silica.")
endif()

find_package(Qt5 COMPONENTS Core Gui Network Qml Quick DBus WebSockets Concurrent LinguistTools REQUIRED)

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
    src/harbour-sailslack.cpp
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
    vendor/async/future/pri/asyncfuture.h
)

qt5_add_dbus_adaptor(SOURCES src/harbour.sailslack.xml
    notificationlistener.h NotificationListener sailslack_adaptor SailslackAdaptor)

set(RESOURCES
    data.qrc
)

file(GLOB TS_FILES translations/*.ts)
qt5_add_translation(QM_FILES ${TS_FILES})

add_executable(harbour-sailslack
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
    ${QM_FILES}
)

target_compile_definitions(harbour-sailslack PRIVATE
    APP_VERSION="${PROJECT_VERSION}"
    SLACK_CLIENT_ID="${SLACK_CLIENT_ID}"
    SLACK_CLIENT_SECRET="${SLACK_CLIENT_SECRET}"
    $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
)

target_include_directories(harbour-sailslack PRIVATE
    src
    vendor/async/future/pri
    ${SAILFISH_INCLUDE_DIRS}
    ${NEMONOTIFICATIONS_INCLUDE_DIRS}
    ${CONNMAN_INCLUDE_DIRS}
)

target_link_libraries(harbour-sailslack PRIVATE
    Qt5::Core Qt5::Gui Qt5::Network Qt5::Qml Qt5::Quick Qt5::DBus Qt5::WebSockets Qt5::Concurrent
    ${SAILFISH_LDFLAGS}
    ${NEMONOTIFICATIONS_LDFLAGS}
    ${CONNMAN_LDFLAGS}
    ${QT5EMBEDWIDGET_LDFLAGS}
)

install(TARGETS harbour-sailslack RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(DIRECTORY qml DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/harbour-sailslack)

install(FILES ${QM_FILES} DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/harbour-sailslack/translations)

install(FILES harbour-sailslack.desktop DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)

foreach(SIZE 86x86 108x108 128x128 256x256)
    install(FILES icons/${SIZE}/harbour-sailslack.png
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/${SIZE}/apps)
endforeach()
