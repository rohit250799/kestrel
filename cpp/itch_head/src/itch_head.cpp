#include "kestrel/itch_head.hpp"
#include "kestrel/Errorcode.h"
#include "kestrel/file_functions.hpp"
#include "kestrel/memory_mapped_region.hpp"
#include "kestrel/file_descriptor_wrapper.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <ostream>
#include <iostream>
#include <stdexcept>
#include <sys/mman.h>
#include <unistd.h>

namespace kestrel::itch_head {

const std::filesystem::path& ITCH_Head::get_new_valid_file_path() {
    return new_valid_file_path;
}

ITCH_Head::ITCH_Head(const bool flag, uint64_t iteration_end_value)
    : bytes_flag(flag),
    parsing_end_value(iteration_end_value)
{
    const auto memory_span = region_.view();
    mapped_memory_region_ = memory_span.data();
    input_file_size_ = memory_span.size();
    mapped_memory_region_end_ = mapped_memory_region_ + input_file_size_;
}

size_t ITCH_Head::get_input_file_size() noexcept { return input_file_size_; }

bool ITCH_Head::check_new_valid_file_not_empty() {
    if (std::filesystem::exists(new_valid_file_path) && !std::filesystem::is_empty(new_valid_file_path)) {
        return true;
    }
    return false;
}

kestrel::io::Error_codes ITCH_Head::parse_input_file_by_messages(std::ofstream& ofs) {
    uint16_t message_length_value = {0};
    auto first_byte_mapped_file = mapped_memory_region_[0];
    auto second_byte_mapped_file = mapped_memory_region_[0];
    uint32_t message_count{};
    size_t i = 0;

    for (size_t j=0; j<parsing_end_value; ++j) {
        if (message_count == parsing_end_value)
            return kestrel::io::Error_codes::None;

        size_t first_byte_mapped_file_index = i + message_length_value;
        size_t second_byte_mapped_file_index = i + message_length_value + 1;
        first_byte_mapped_file = mapped_memory_region_[first_byte_mapped_file_index];
        second_byte_mapped_file = mapped_memory_region_[second_byte_mapped_file_index];

        std::uint8_t temp_buffer[2] = {
            static_cast<uint8_t>(first_byte_mapped_file),
            static_cast<uint8_t>(second_byte_mapped_file)
        };
        message_length_value = kestrel::io::decode_big_endian_message_length(temp_buffer);
        if (kestrel::io::write_message_to_new_file(reinterpret_cast<const char*>(&mapped_memory_region_[first_byte_mapped_file_index]), 2 + message_length_value, ofs) == kestrel::io::Error_codes::None) {
            successful_flag_ops_count += 1;
            message_count += 1;
            i = second_byte_mapped_file_index + 1;
            continue;
        }
        return kestrel::io::Error_codes::IO_Error;
    }
    return kestrel::io::Error_codes::None;
}

kestrel::io::Error_codes ITCH_Head::parse_input_file_by_bytes(std::ofstream& ofs) {
    uint16_t message_length_value = {0};
    auto first_byte_mapped_file = mapped_memory_region_[0];
    auto second_byte_mapped_file = mapped_memory_region_[0];
    uint64_t total_bytes_parsed{};
    uint64_t expected_total_bytes_parsed{};
    size_t i = 0;
    for (size_t j=0; j <= parsing_end_value; ++j) {
        size_t first_byte_mapped_file_index = i + message_length_value;
        size_t second_byte_mapped_file_index = i + message_length_value + 1;
        first_byte_mapped_file = mapped_memory_region_[first_byte_mapped_file_index];
        second_byte_mapped_file = mapped_memory_region_[second_byte_mapped_file_index];

        std::uint8_t temp_buffer[2] = {
            static_cast<uint8_t>(first_byte_mapped_file),
            static_cast<uint8_t>(second_byte_mapped_file)
        };

        message_length_value = kestrel::io::decode_big_endian_message_length(temp_buffer);
        expected_total_bytes_parsed += (message_length_value + 2);
        if (expected_total_bytes_parsed > parsing_end_value)
            return kestrel::io::Error_codes::None;
        if(kestrel::io::write_message_to_new_file(reinterpret_cast<const char*>(&mapped_memory_region_[first_byte_mapped_file_index]), message_length_value+2, ofs) == kestrel::io::Error_codes::None) {
            total_bytes_parsed = expected_total_bytes_parsed;
            i = second_byte_mapped_file_index + 1;
            continue;
        }
        return kestrel::io::Error_codes::IO_Error;
    }
    return kestrel::io::Error_codes::None;
}

bool ITCH_Head::parse_input_file() {
    std::ofstream ofs(new_valid_file_path, std::ios_base::binary);
    std::filesystem::permissions(new_valid_file_path, std::filesystem::perms::owner_write, std::filesystem::perm_options::add);
    io::Error_codes parsing_file_result {kestrel::io::Error_codes::None};
    if (bytes_flag) {
        parsing_file_result = parse_input_file_by_bytes(ofs);
        if (parsing_file_result == kestrel::io::Error_codes::None)
            return true;
        return false;
    }
    parsing_file_result = parse_input_file_by_messages(ofs);
    if (parsing_file_result == kestrel::io::Error_codes::None)
        return true;
    return false;
}

bool ITCH_Head::process_market_data(const char* filepath) noexcept {
    io::Error_codes parsing_file_result {kestrel::io::Error_codes::None};
    std::ofstream ofs(new_valid_file_path, std::ios_base::binary);
    if (bytes_flag)
        parsing_file_result = parse_input_file_by_bytes(ofs);
    else 
        parsing_file_result = parse_input_file_by_messages(ofs);
    if (parsing_file_result == kestrel::io::Error_codes::None)
        return true;
    return false;
}

ITCH_Head::~ITCH_Head() {
}

} // kestrel::itch_head
