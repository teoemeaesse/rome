cmake_minimum_required(VERSION 3.14)
project(core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

option(BUILD_TESTS "Build unit tests" OFF)
option(BUILD_SHARED_CORE "Build core as a shared library" ON)
option(ENABLE_METRICS "Define RM_METRICS" ON)

file(GLOB_RECURSE CORE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
list(REMOVE_ITEM CORE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/entry/entry.cpp)

if(BUILD_SHARED_CORE)
    add_library(core SHARED ${CORE_SOURCES})
else()
    add_library(core STATIC ${CORE_SOURCES})
endif()
add_library(core::core ALIAS core)

set(JSON_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib/json/include)
if(NOT EXISTS ${JSON_INCLUDE_DIR}/nlohmann/json.hpp)
    message(
        FATAL_ERROR
            "nlohmann/json headers not found. Run ./configure.sh from the repository root."
    )
endif()

target_compile_definitions(core PRIVATE RM_EXPORT_ON RM_ASSERTS_ON
                                        $<$<CONFIG:Debug>:RM_DEBUG_ON>)
if(ENABLE_METRICS)
    target_compile_definitions(core PUBLIC RM_METRICS)
endif()

target_include_directories(
    core
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
           $<BUILD_INTERFACE:${JSON_INCLUDE_DIR}> $<INSTALL_INTERFACE:include>
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
            ${CMAKE_CURRENT_SOURCE_DIR}/lib/SDL/include)

set_target_properties(
    core
    PROPERTIES POSITION_INDEPENDENT_CODE ON
               BUILD_RPATH "@loader_path"
               INSTALL_RPATH "@loader_path")

if(NOT BUILD_TESTS)
    set_target_properties(
        core
        PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
                   LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
                   ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
endif()

if(UNIX)
    target_link_libraries(core PUBLIC pthread dl m)
endif()

if(APPLE)
    target_link_libraries(
        core
        PUBLIC "-framework Cocoa" "-framework Foundation"
               "-framework CoreAudio" "-framework IOKit"
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib/SDL/build/libSDL3.a)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(
    TARGETS core
    EXPORT coreTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(
    DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/ ${JSON_INCLUDE_DIR}/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    PATTERN ".DS_Store" EXCLUDE)

install(
    EXPORT coreTargets
    FILE coreTargets.cmake
    NAMESPACE core::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/coreConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/coreConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/coreConfigVersion.cmake
    VERSION 1.0.0
    COMPATIBILITY SameMajorVersion)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/coreConfig.cmake
              ${CMAKE_CURRENT_BINARY_DIR}/coreConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
