find_package(cpptrace CONFIG REQUIRED)
find_package(CURL REQUIRED)
find_package(FFMPEG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(libopenmpt CONFIG REQUIRED)
find_package(RapidJSON CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_mixer CONFIG REQUIRED)
find_package(Threads REQUIRED)
find_package(utf8cpp CONFIG REQUIRED)
find_package(ZLIB MODULE REQUIRED)

# Pango's vcpkg port exports pkg-config metadata, including its static dependencies.
find_package(PkgConfig REQUIRED)
set(PKG_CONFIG_ARGN ${PKG_CONFIG_ARGN} --static)
pkg_check_modules(PANGO REQUIRED IMPORTED_TARGET "pangocairo>=1.56" pangoft2)

file(GLOB_RECURSE framework_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp"
)
list(FILTER framework_sources EXCLUDE REGEX "/Platform/Platform[^/]+\\.cpp$")
list(APPEND framework_sources Platform/PlatformCommon.cpp "${platform_source}")

add_library(SexyAppFramework STATIC ${framework_sources})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${framework_sources})

set(LAWN_BUILD_NUMBER -1)
if(NOT "${PROJECT_VERSION_TWEAK}" STREQUAL "")
    set(LAWN_BUILD_NUMBER "${PROJECT_VERSION_TWEAK}")
endif()
configure_file(BuildInfo.hpp.in BuildInfo.hpp @ONLY)

target_include_directories(SexyAppFramework
    PUBLIC ${FFMPEG_INCLUDE_DIRS}
    PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}"
)
target_link_directories(SexyAppFramework PUBLIC ${FFMPEG_LIBRARY_DIRS})

target_link_libraries(SexyAppFramework PUBLIC
    SDL3::SDL3
    SDL3_mixer::SDL3_mixer
    libopenmpt::libopenmpt
    ZLIB::ZLIB
    glm::glm
    glad::glad
    imgui::imgui
    RapidJSON
    ${FFMPEG_LIBRARIES}
    utf8cpp::utf8cpp
    CURL::libcurl
    cpptrace::cpptrace
    Threads::Threads
    ImageLib
    PakLib
    PRIVATE PkgConfig::PANGO
)

if(WIN32)
    target_link_libraries(SexyAppFramework PRIVATE advapi32 shell32 version)
endif()

if(SEXY_USE_CONTROLLER)
    target_compile_definitions(SexyAppFramework PUBLIC SEXY_USE_CONTROLLER)
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_compile_definitions(SexyAppFramework PUBLIC SEXY_IS_X64)
else()
    target_compile_definitions(SexyAppFramework PUBLIC SEXY_IS_X86)
endif()

target_precompile_headers(SexyAppFramework PRIVATE
    <algorithm>
    <array>
    <format>
    <map>
    <memory>
    <print>
    <span>
    <string>
    <vector>
    <SDL3/SDL.h>
    <glad/glad.h>
    <glm/glm.hpp>
)
