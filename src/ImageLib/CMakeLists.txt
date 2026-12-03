find_package(Stb REQUIRED)

add_library(ImageLib STATIC ImageLib.cpp ImageLib.hpp StbImage.cpp)
target_include_directories(ImageLib
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
    PRIVATE ${Stb_INCLUDE_DIR}
)
target_link_libraries(ImageLib PUBLIC SexyShared PRIVATE PakLib)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    # stb_image_write initializes its C structs with {0}.
    set_source_files_properties(StbImage.cpp PROPERTIES COMPILE_OPTIONS -Wno-missing-field-initializers)
endif()
