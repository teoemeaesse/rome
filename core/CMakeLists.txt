cmake_minimum_required(VERSION 3.14)
project(core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

option(BUILD_TESTS "Build unit tests" OFF)
option(BUILD_SHARED_CORE "Build core as a shared library" ON)
option(ENABLE_METRICS "Define RM_METRICS" ON)
option(ENABLE_SANITIZERS
       "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(ENABLE_COVERAGE "Record which lines run, for llvm-cov" OFF)

if(ENABLE_SANITIZERS)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        message(FATAL_ERROR "ENABLE_SANITIZERS can't be used in Release mode.")
    endif()
    # The metrics allocator hides mismatched new and delete calls
    set(ENABLE_METRICS OFF)
    set(SANITIZER_FLAGS -fsanitize=address,undefined)
    set(SANITIZER_COMPILE_FLAGS ${SANITIZER_FLAGS} -fno-sanitize-recover=all
                                -fno-omit-frame-pointer)
endif()

if(ENABLE_COVERAGE AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "ENABLE_COVERAGE needs Clang.")
endif()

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
if(ENABLE_SANITIZERS)
    target_compile_options(core PUBLIC ${SANITIZER_COMPILE_FLAGS})
    target_link_options(core PUBLIC ${SANITIZER_FLAGS})
endif()
if(ENABLE_COVERAGE)
    target_compile_options(core PUBLIC -fprofile-instr-generate
                                       -fcoverage-mapping)
    target_link_options(core PUBLIC -fprofile-instr-generate)
endif()

target_include_directories(
    core
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
           $<BUILD_INTERFACE:${JSON_INCLUDE_DIR}> $<INSTALL_INTERFACE:include>
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
            ${CMAKE_CURRENT_SOURCE_DIR}/lib/SDL/include)

if(APPLE)
    set(RPATH_ORIGIN "@loader_path")
else()
    set(RPATH_ORIGIN "$ORIGIN")
endif()

set_target_properties(
    core
    PROPERTIES POSITION_INDEPENDENT_CODE ON
               BUILD_RPATH "${RPATH_ORIGIN}"
               INSTALL_RPATH "${RPATH_ORIGIN}")

if(NOT BUILD_TESTS)
    set_target_properties(
        core
        PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
                   ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
endif()

if(UNIX)
    target_link_libraries(core PUBLIC pthread dl m)
endif()

if(APPLE)
    target_link_libraries(
        core
        PUBLIC "-framework Cocoa" "-framework Foundation" "-framework CoreAudio"
               "-framework IOKit"
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib/SDL/build/libSDL3.a)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

foreach(tool generate_uuid generate_digest)
    add_executable(${tool} ${CMAKE_CURRENT_SOURCE_DIR}/tools/${tool}.cpp)
    target_link_libraries(${tool} PRIVATE core)
    set_target_properties(${tool} PROPERTIES INSTALL_RPATH
                                             "${RPATH_ORIGIN}/../lib")
    install(TARGETS ${tool} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endforeach()

add_library(core_entry INTERFACE)
add_library(core::entry ALIAS core_entry)
set_target_properties(core_entry PROPERTIES EXPORT_NAME entry)
target_sources(
    core_entry
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/entry/entry.cpp>
        $<INSTALL_INTERFACE:$<INSTALL_PREFIX>/${CMAKE_INSTALL_DATADIR}/core/entry.cpp>
)
target_link_libraries(core_entry INTERFACE core)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/entry/entry.cpp
        DESTINATION ${CMAKE_INSTALL_DATADIR}/core)

install(
    TARGETS core core_entry
    EXPORT coreTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})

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
