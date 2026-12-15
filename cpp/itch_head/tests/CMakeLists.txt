cmake_minimum_required(VERSION 3.25...4.2.3)

add_executable(itch_head_tests
    unit/test_itch_head.cpp
    # other files in tests/unit can also be added here
)

#if tests need access to private headers inside itch_head/src, add that
target_include_directories(itch_head_tests PRIVATE ../src)

target_link_libraries(itch_head_tests PRIVATE
    itch_head_library
    utils_library
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(itch_head_tests)
