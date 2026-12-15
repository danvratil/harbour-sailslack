find_package(Qt${QT_MAJOR} COMPONENTS Test REQUIRED)

set(UNIT_TESTS messageformatter requestutils notification slackclient storage teamsmodel)

# Besides the log, each test writes JUnit with the message of each failed check
foreach(NAME ${UNIT_TESTS} pages)
    set(QTEST_OUTPUT_${NAME} -o ${PROJECT_BINARY_DIR}/qtest-${NAME}.xml,junitxml -o -,txt)
endforeach()

foreach(NAME ${UNIT_TESTS})
    add_executable(tst_${NAME} tst_${NAME}.cpp fakeslack.h)
    target_link_libraries(tst_${NAME} PRIVATE sailslack-core Qt${QT_MAJOR}::Test)
    add_test(NAME ${NAME} COMMAND tst_${NAME} ${QTEST_OUTPUT_${NAME}})
endforeach()

# The pages need the QML of the app
list(TRANSFORM RESOURCES PREPEND ${PROJECT_SOURCE_DIR}/ OUTPUT_VARIABLE PAGE_RESOURCES)
add_executable(tst_pages tst_pages.cpp fakeslack.h ${PAGE_RESOURCES})
target_link_libraries(tst_pages PRIVATE sailslack-core Qt${QT_MAJOR}::Test)
add_test(NAME pages COMMAND tst_pages ${QTEST_OUTPUT_pages})

# The Lomiri components need OpenGL, so on Ubuntu Touch run ctest under xvfb-run
if(FLAVOR STREQUAL "uuitk")
    set(TEST_PLATFORM "QT_QPA_PLATFORM=xcb")
else()
    set(TEST_PLATFORM "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()

# Each test gets an empty home, so it never sees the settings or the cache of a real user
foreach(NAME ${UNIT_TESTS} pages)
    set(TEST_HOME ${CMAKE_CURRENT_BINARY_DIR}/home-${NAME})
    file(MAKE_DIRECTORY ${TEST_HOME})
    set_tests_properties(${NAME} PROPERTIES ENVIRONMENT
        "HOME=${TEST_HOME};XDG_CONFIG_HOME=${TEST_HOME}/.config;XDG_DATA_HOME=${TEST_HOME}/.local/share;XDG_CACHE_HOME=${TEST_HOME}/.cache;${TEST_PLATFORM}")
endforeach()

# Qt Quick, Kirigami, fontconfig and the Qt network information plugin keep memory after the engine is deleted, so
# LeakSanitizer and valgrind would fail the page test on it; they still check the unit tests for leaks
set_property(TEST pages APPEND PROPERTY ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;VALGRIND_OPTS=--errors-for-leak-kinds=none")
