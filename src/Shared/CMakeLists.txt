# Header-only utilities shared by ImageLib, PakLib and the framework.
file(GLOB_RECURSE shared_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp"
)

add_library(SexyShared INTERFACE ${shared_sources})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${shared_sources})
target_include_directories(SexyShared INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
