cmake_minimum_required(VERSION 3.25...4.2.3)

enable_testing()

add_subdirectory(include/tests/ )

add_library(itch_filter_library src/itch_filter.cpp)
target_include_directories(itch_filter_library PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(itch_filter_library PRIVATE utils_library)