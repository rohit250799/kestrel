cmake_minimum_required(VERSION 3.25...4.2.3)

add_library(utils_library
    src/file_functions.cpp
    src/file_descriptor_wrapper.cpp
    src/memory_mapped_region.cpp
)
target_include_directories(utils_library PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
