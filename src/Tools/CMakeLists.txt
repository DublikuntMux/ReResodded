find_package(Freetype REQUIRED)
find_package(Stb REQUIRED)

add_executable(ResoddedTools
    Main.cpp
    Xml.cpp
    FontBuilder.cpp
    Pak.cpp
    Resources.cpp
    Definitions.cpp
    Gui.cpp
    EffectEditors.cpp
    ../TodLib/Definition.cpp
    ../TodLib/Attachment.cpp
    ../TodLib/EffectSystem.cpp
    ../TodLib/FilterEffect.cpp
    ../TodLib/ReanimAtlas.cpp
    ../TodLib/Reanimator.cpp
    ../TodLib/OriginalCompiledDefinition.cpp
    ../TodLib/TodCommon.cpp
    ../TodLib/TodDebug.cpp
    ../TodLib/TodParticle.cpp
    ../TodLib/TodStringFile.cpp
    ../TodLib/Trail.cpp
    ../Lawn/Common/Resources.cpp
)
target_include_directories(ResoddedTools PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/Lawn"
    ${Stb_INCLUDE_DIR}
)
target_link_libraries(ResoddedTools PRIVATE SexyAppFramework Freetype::Freetype)
set_target_properties(ResoddedTools PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}/Export>")
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set_target_properties(ResoddedTools PROPERTIES BUILD_RPATH "$ORIGIN")
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    target_compile_options(ResoddedTools PRIVATE -Wno-unused-variable)
endif()
