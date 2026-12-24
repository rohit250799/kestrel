#include <gtest/gtest.h>
#include "kestrel/itch_head.hpp"
#include "kestrel/file_functions.hpp"
#include "kestrel/memory_mapped_region.hpp"
#include <cassert>
#include <filesystem>
#include <cstdint>


TEST(test_itch_head_class, BasicAssertions) {
    EXPECT_STRNE("hello", "world");
    EXPECT_EQ(7*6, 42);
}

TEST(test_itch_head_class, New_valid_file_exists_in_path) {
    auto form_selection = "--msgs";
    auto num = 100;
    kestrel::itch_head::ITCH_Head my_itch_head(false, num);
    bool parsing_result = my_itch_head.process_market_data();
    ASSERT_EQ(std::filesystem::exists(my_itch_head.get_new_valid_file_path()), true) << "File does not exist in path \n";
    ASSERT_EQ(parsing_result, true) << "File could not be parsed";
    return;
}

TEST(test_itch_head_class, Input_file_exists_in_path) {
    ASSERT_EQ(std::filesystem::exists("/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50"), true);
    ASSERT_FALSE(std::filesystem::is_empty("/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50"));
    return;
}

TEST(test_itch_head_class, Check_right_message_number_copied_to_input_file) {
    constexpr uint32_t expected_messages = 100;
    kestrel::itch_head::ITCH_Head my_itch_head(false, expected_messages);
    ASSERT_TRUE(my_itch_head.process_market_data()) << "Parsing result returned false";
    auto input_file_messages_count =
        kestrel::io::parse_input_file_and_get_total_messages_count();
    ASSERT_EQ(expected_messages, input_file_messages_count)
        << "New binary file does not have expected number of messages";
}
