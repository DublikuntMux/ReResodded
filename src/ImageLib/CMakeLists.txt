find_package(PNG REQUIRED)
find_package(JPEG REQUIRED)
find_package(GIF REQUIRED)

file(GLOB_RECURSE imagelib_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp"
)

add_library(ImageLib STATIC ${imagelib_sources})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${imagelib_sources})
target_include_directories(ImageLib
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
)
target_link_libraries(ImageLib
    PUBLIC SexyShared
    PRIVATE PakLib PNG::PNG JPEG::JPEG GIF::GIF
)
