cmake_minimum_required(VERSION 3.25...4.2.3)
project(KestrelProject VERSION 0.1 LANGUAGES CXX)

enable_testing()
include(CTest)

if(BUILD_TESTING)
   find_package(GTest REQUIRED)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(cpp/utils)
add_subdirectory(cpp/itch_stat)
add_subdirectory(cpp/itch_filter)
add_subdirectory(cpp/itch_head)

add_executable(kestrel cpp/src/main.cpp)
target_link_libraries(kestrel
    PUBLIC
        utils_library
    PRIVATE
        itch_stat_library
        itch_filter_library
        itch_head_library
)

