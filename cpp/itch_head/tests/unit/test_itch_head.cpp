#include <cstdint>
#include <gtest/gtest.h>
#include "kestrel/itch_head.hpp"
#include "kestrel/file_functions.hpp"
#include <cassert>
#include <filesystem>

TEST(test_itch_head_class, BasicAssertions) {
    EXPECT_STRNE("hello", "world");
    EXPECT_EQ(7*6, 42);
}

TEST(test_itch_head_class, New_valid_file_exists_in_path) {
    auto form_selection = "--msgs";
    auto num = 100;
    kestrel::itch_head::ITCH_Head my_itch_head(false, num);
    ASSERT_EQ(std::filesystem::exists(my_itch_head.get_new_valid_file_path()), true) << "File does not exist in path \n";
    return;
}

TEST(test_itch_head_class, Input_file_exists_in_path) {
    ASSERT_EQ(std::filesystem::exists("/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50"), true);
    ASSERT_FALSE(std::filesystem::is_empty("/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50"));
    return;
}

TEST(test_itch_head_class, Check_input_file_size_validity) {
    const std::filesystem::path input_file_path = "/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50";
    uintmax_t input_file_size {std::filesystem::file_size(input_file_path)};
    int input_file_fd {kestrel::io::open_binary_file_and_get_descriptor()};
    ASSERT_EQ(kestrel::io::get_binary_file_size(input_file_fd), input_file_size) << "Input file sizes do not match \n";
    return;
}

TEST(test_itch_head_class, Check_input_file_size_not_more_than_9gb) {
    const std::filesystem::path input_file_path = "/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50";
    uintmax_t input_file_size {std::filesystem::file_size(input_file_path)};
    constexpr std::size_t file_ceiling_size = 9ULL << 30;
    constexpr std::size_t file_floor_size = 8ULL << 30;
    ASSERT_TRUE(input_file_size > file_floor_size &&  input_file_size < file_ceiling_size);
    return;
}
