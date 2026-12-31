if(ENABLE_SANITIZERS)
    add_compile_options(${SANITIZER_COMPILE_FLAGS})
    add_link_options(${SANITIZER_FLAGS})
endif()

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/b514bdc898e2951020cbdca1304b75f5950d1f59.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(googletest)

add_compile_definitions("$<$<CONFIG:Debug>:RM_ASSERTS_ON;RM_DEBUG_ON>")

file(GLOB_RECURSE TEST_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
list(FILTER TEST_SOURCES EXCLUDE REGEX "/plugin/fixtures/")

set(TEST_PLUGIN_DIR ${CMAKE_CURRENT_BINARY_DIR}/plugins)

add_executable(core_tests ${TEST_SOURCES})
target_link_libraries(core_tests PRIVATE core gtest_main)
target_include_directories(core_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Builds fixtures/<name>.cpp into its own folder of a test plugin directory
function(add_test_plugin directory name)
    set(target test_plugin_${directory}_${name})
    set(folder ${TEST_PLUGIN_DIR}/${directory}/${name})

    add_library(${target} SHARED plugin/fixtures/${name}.cpp)
    target_link_libraries(${target} PRIVATE core)
    if(APPLE AND ENABLE_SANITIZERS)
        # On macOS, AddressSanitizer never forgets the globals of a closed library
        target_compile_options(${target} PRIVATE "SHELL:-mllvm -asan-globals=0")
    endif()
    set_target_properties(
        ${target}
        PROPERTIES PREFIX ""
                   OUTPUT_NAME ${name}
                   LIBRARY_OUTPUT_DIRECTORY ${folder})
    configure_file(plugin/fixtures/plugin.json.in ${folder}/plugin.json @ONLY)
    add_dependencies(core_tests ${target})
endfunction()

add_test_plugin(basic standalone)
add_test_plugin(basic dependency)
add_test_plugin(basic dependent)
add_test_plugin(cycle ping)
add_test_plugin(cycle pong)
add_test_plugin(failing hookless)
add_test_plugin(failing refusing)
add_test_plugin(failing throwing_load)
add_test_plugin(failing throwing_unload)

target_compile_definitions(
    core_tests
    PRIVATE RM_TEST_PLUGIN_DIR="${TEST_PLUGIN_DIR}"
            RM_TEST_PLUGIN_FILE="$<TARGET_FILE:test_plugin_basic_standalone>")

include(GoogleTest)
gtest_discover_tests(core_tests DISCOVERY_MODE PRE_TEST)

# macOS debug code signing
if(APPLE AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    find_program(CODESIGN_EXECUTABLE codesign REQUIRED)
    find_program(DSYMUTIL_EXECUTABLE dsymutil REQUIRED)

    set(DEBUG_ENTITLEMENTS
        "${PROJECT_SOURCE_DIR}/cmake/macos/debug.entitlements")

    add_custom_command(
        TARGET core_tests
        POST_BUILD
        COMMAND "${DSYMUTIL_EXECUTABLE}" "$<TARGET_FILE:core_tests>"
        COMMAND "${CODESIGN_EXECUTABLE}" --force --sign - --entitlements
                "${DEBUG_ENTITLEMENTS}" "$<TARGET_FILE:core_tests>"
        COMMAND "${CODESIGN_EXECUTABLE}" --verify "$<TARGET_FILE:core_tests>"
        COMMENT "Generating debug symbols and signing core_tests"
        VERBATIM)

    set_property(
        TARGET core_tests
        APPEND
        PROPERTY LINK_DEPENDS "${DEBUG_ENTITLEMENTS}")
endif()
