find_package(Freetype REQUIRED)

file(GLOB_RECURSE tools_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp"
    "${PROJECT_SOURCE_DIR}/src/TodLib/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/TodLib/*.hpp"
)
list(APPEND tools_sources "${PROJECT_SOURCE_DIR}/src/Lawn/Common/Resources.cpp")

add_executable(ResoddedTools ${tools_sources})
source_group(TREE "${PROJECT_SOURCE_DIR}/src" FILES ${tools_sources})
target_include_directories(ResoddedTools PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/Lawn"
)
target_link_libraries(ResoddedTools PRIVATE SexyAppFramework Freetype::Freetype)
set_target_properties(ResoddedTools PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}/Export>")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set_target_properties(ResoddedTools PROPERTIES BUILD_RPATH "$ORIGIN")
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    target_compile_options(ResoddedTools PRIVATE -Wno-unused-variable)
endif()
