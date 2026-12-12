set(DESKTOP_FILE_NAME harbour-sailslack.desktop)

# The minimum SDK framework for the manifest: Clickable sets SDK_FRAMEWORK
if(DEFINED ENV{SDK_FRAMEWORK})
    set(CLICK_FRAMEWORK "$ENV{SDK_FRAMEWORK}")
else()
    set(CLICK_FRAMEWORK "ubuntu-sdk-20.04")
endif()

set(CLICK_FRAMEWORK_BASE "@CLICK_FRAMEWORK_BASE@") # Clickable replaces this value, not CMake

# The target architecture for the manifest
if(DEFINED ENV{ARCH})
    set(CLICK_ARCH "$ENV{ARCH}")
else()
    execute_process(
        COMMAND dpkg-architecture -qDEB_HOST_ARCH
        OUTPUT_VARIABLE CLICK_ARCH
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
endif()

configure_file(manifest.json.in ${CMAKE_CURRENT_BINARY_DIR}/manifest.json)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/manifest.json DESTINATION ${CMAKE_INSTALL_PREFIX})
install(FILES harbour-sailslack.apparmor DESTINATION /)
install(FILES ${DESKTOP_FILE_NAME} DESTINATION /)
