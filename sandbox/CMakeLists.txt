cmake_minimum_required(VERSION 3.10)
project(sandbox LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE SANDBOX_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
list(APPEND SANDBOX_SOURCES
     ${CMAKE_CURRENT_SOURCE_DIR}/../core/src/entry/entry.cpp)
add_executable(sandbox ${SANDBOX_SOURCES})

target_compile_definitions(sandbox PRIVATE RM_EXPORT_ON RM_ASSERTS_ON)
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG")
    target_compile_definitions(sandbox PRIVATE NDEBUG)
elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g")
    target_compile_definitions(sandbox PRIVATE RM_DEBUG_ON)
endif()

target_include_directories(sandbox PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

set(CORE_PREFIX
    ""
    CACHE PATH "Path to core install prefix (dist folder)")
if(NOT CORE_PREFIX)
    message(FATAL_ERROR "Set -DCORE_PREFIX=/path/to/dist")
endif()

find_package(core CONFIG REQUIRED PATHS "${CORE_PREFIX}")
add_subdirectory(../engine ${CMAKE_CURRENT_BINARY_DIR}/engine_build)

target_link_libraries(sandbox PRIVATE core::core)

get_property(ENGINE_PLUGIN_TARGETS GLOBAL PROPERTY ROME_ENGINE_PLUGIN_TARGETS)
set(ENGINE_PLUGIN_PATHS "")
foreach(plugin_target IN LISTS ENGINE_PLUGIN_TARGETS)
    add_dependencies(sandbox ${plugin_target})
    target_include_directories(
        sandbox
        PRIVATE
            "$<TARGET_PROPERTY:${plugin_target},INTERFACE_INCLUDE_DIRECTORIES>")

    if(ENGINE_PLUGIN_PATHS)
        string(APPEND ENGINE_PLUGIN_PATHS "|")
    endif()
    string(APPEND ENGINE_PLUGIN_PATHS "$<TARGET_FILE:${plugin_target}>")
endforeach()

target_compile_definitions(
    sandbox PRIVATE RM_ENGINE_PLUGIN_PATHS="${ENGINE_PLUGIN_PATHS}")

set_target_properties(
    sandbox
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
               LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
               ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)

# macOS debug code signing.
if(APPLE AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    find_program(CODESIGN_EXECUTABLE codesign REQUIRED)
    find_program(DSYMUTIL_EXECUTABLE dsymutil REQUIRED)

    set(DEBUG_ENTITLEMENTS
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/macos/debug.entitlements")

    add_custom_command(
        TARGET sandbox
        POST_BUILD
        COMMAND "${DSYMUTIL_EXECUTABLE}" "$<TARGET_FILE:sandbox>"
        COMMAND "${CODESIGN_EXECUTABLE}" --force --sign - --entitlements
                "${DEBUG_ENTITLEMENTS}" "$<TARGET_FILE:sandbox>"
        COMMAND "${CODESIGN_EXECUTABLE}" --verify "$<TARGET_FILE:sandbox>"
        COMMENT "Generating debug symbols and signing sandbox"
        VERBATIM)

    set_property(
        TARGET sandbox
        APPEND
        PROPERTY LINK_DEPENDS "${DEBUG_ENTITLEMENTS}")
endif()
