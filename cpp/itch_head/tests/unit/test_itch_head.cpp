#include <gtest/gtest.h>
#include "kestrel/itch_head.hpp"
#include <cassert>
#include <filesystem>

TEST(test_itch_head_class, BasicAssertions) {
    EXPECT_STRNE("hello", "world");
    EXPECT_EQ(7*6, 42);
}

TEST(test_itch_head_class, New_valid_file_empty_on_creation) {
    auto form_selection = "--msgs";
    auto num = 100;
    kestrel::itch_head::ITCH_Head my_itch_head(false, num);
    ASSERT_EQ(std::filesystem::exists(my_itch_head.get_new_valid_file_path()), true) << "File does not exist in path \n";
    return;
}
