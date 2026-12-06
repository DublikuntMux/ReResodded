file(GLOB_RECURSE paklib_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp"
)

add_library(PakLib STATIC ${paklib_sources})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${paklib_sources})
target_include_directories(PakLib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(PakLib PUBLIC SexyShared)
