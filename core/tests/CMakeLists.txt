include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/b514bdc898e2951020cbdca1304b75f5950d1f59.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(googletest)

add_compile_definitions(RM_ASSERTS_ON RM_DEBUG_ON)

foreach(fixture test_plugin dependency_plugin dependent_plugin)
    add_library(core_${fixture} SHARED plugin/${fixture}.cpp)
    target_link_libraries(core_${fixture} PRIVATE core)
endforeach()

target_compile_definitions(
    core_dependent_plugin
    PRIVATE
        RM_TEST_DEPENDENCY_PLUGIN_FILE="$<TARGET_FILE_NAME:core_dependency_plugin>"
)

file(GLOB_RECURSE TEST_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
list(FILTER TEST_SOURCES EXCLUDE REGEX "_plugin\\.cpp$")

add_executable(core_tests ${TEST_SOURCES})
add_dependencies(core_tests core_test_plugin core_dependency_plugin
                 core_dependent_plugin)
target_link_libraries(core_tests PRIVATE core gtest_main)
target_compile_definitions(
    core_tests
    PRIVATE RM_TEST_PLUGIN_PATH="$<TARGET_FILE:core_test_plugin>"
            RM_TEST_DEPENDENT_PLUGIN_PATH="$<TARGET_FILE:core_dependent_plugin>")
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
