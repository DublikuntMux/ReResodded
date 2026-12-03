add_library(PakLib STATIC PakInterface.cpp PakInterface.hpp)
target_include_directories(PakLib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(PakLib PUBLIC SexyShared)
