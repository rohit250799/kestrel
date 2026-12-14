cmake_minimum_required(VERSION 3.25...4.2.3)

enable_testing()

add_library(itch_head_library src/itch_head.cpp)
target_include_directories(itch_head_library PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(itch_head_library PRIVATE utils_library)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
    