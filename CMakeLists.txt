cmake_minimum_required(VERSION 3.28)

set(LAWN_VERSION "0.0.0" CACHE STRING "Version embedded in the game")
project(ReResodded VERSION "${LAWN_VERSION}" LANGUAGES C CXX)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(SEXY_USE_CONTROLLER "Enable controller input" ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
    add_custom_target(copy_compile_commands ALL
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${CMAKE_BINARY_DIR}/compile_commands.json"
            "${PROJECT_SOURCE_DIR}/compile_commands.json"
        VERBATIM
    )
endif()

add_compile_definitions($<$<CONFIG:Debug>:DEBUG> $<$<CONFIG:Release>:NDEBUG>)

if(WIN32)
    set(platform_source Platform/PlatformWindows.cpp)
    add_compile_definitions(WIN32 NOMINMAX WIN32_LEAN_AND_MEAN)
    if(MSVC)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
            set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug>:EditAndContinue>$<$<CONFIG:RelWithDebInfo>:ProgramDatabase>")
        endif()
        add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/utf-8;/FS;/MP>")
        add_link_options($<$<CONFIG:Debug>:/INCREMENTAL>)
    endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(platform_source Platform/PlatformLinux.cpp)
    find_program(MOLD mold)
    if(MOLD)
        add_link_options($<$<CONFIG:Debug>:-fuse-ld=mold>)
    endif()
else()
    message(FATAL_ERROR "Unsupported platform '${CMAKE_SYSTEM_NAME}'. Use Windows or Linux.")
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:-Wall;-Wextra;-Wno-unused-parameter>")
endif()

include(CheckIPOSupported)
check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error LANGUAGES C CXX)
if(ipo_supported)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        set(CMAKE_C_COMPILE_OPTIONS_IPO -flto=full)
        set(CMAKE_CXX_COMPILE_OPTIONS_IPO -flto=full)
    endif()
else()
    message(STATUS "Link-time optimization unavailable: ${ipo_error}")
endif()

add_subdirectory(src/Shared)
add_subdirectory(src/ImageLib)
add_subdirectory(src/PakLib)
add_subdirectory(src/SexyAppFramework)
add_subdirectory(src/Tools)
add_subdirectory(src/Lawn)

find_program(CLANG_FORMAT_EXE clang-format)
if(CLANG_FORMAT_EXE)
    file(GLOB_RECURSE style_sources CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/src/*.cpp"
        "${PROJECT_SOURCE_DIR}/src/*.hpp"
    )
    string(JOIN "\n" style_source_list ${style_sources})
    set(style_source_file "${CMAKE_CURRENT_BINARY_DIR}/clang-format-files.txt")
    file(GENERATE OUTPUT "${style_source_file}" CONTENT "${style_source_list}\n")
    add_custom_target(format
        COMMAND "${CLANG_FORMAT_EXE}" --style=file "--files=${style_source_file}" -i
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        COMMENT "Formatting C++ sources and headers"
        VERBATIM
    )
    add_custom_target(format-check
        COMMAND "${CLANG_FORMAT_EXE}" --style=file "--files=${style_source_file}" --dry-run --Werror
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        COMMENT "Checking C++ formatting"
        VERBATIM
    )
endif()

find_program(CLANG_TIDY_EXE clang-tidy)
find_program(RUN_CLANG_TIDY_EXE NAMES run-clang-tidy run-clang-tidy.py)
set(tidy_runner "${RUN_CLANG_TIDY_EXE}")
if(RUN_CLANG_TIDY_EXE MATCHES "[.]py$")
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        set(tidy_runner "${Python3_EXECUTABLE}" "${RUN_CLANG_TIDY_EXE}")
    else()
        unset(tidy_runner)
    endif()
endif()
if(CLANG_TIDY_EXE AND tidy_runner AND CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        # clang-cl 23 does not recognize the MSVC /std:c++23 option.
        list(APPEND tidy_args "-extra-arg=/clang:-std=c++${CMAKE_CXX_STANDARD}")
    endif()
    if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
        list(APPEND tidy_args -extra-arg=--target=i686-pc-windows-msvc)
    endif()
    add_custom_target(tidy
        COMMAND ${tidy_runner} -quiet -clang-tidy-binary "${CLANG_TIDY_EXE}" -p "${CMAKE_BINARY_DIR}" ${tidy_args}
            "[/\\\\]src[/\\\\].*[.]cpp$"
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        COMMENT "Running clang-tidy"
        VERBATIM
    )
endif()
