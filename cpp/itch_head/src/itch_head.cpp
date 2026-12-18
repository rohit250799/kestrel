#include "kestrel/itch_head.hpp"
#include "kestrel/Errorcode.h"
#include "kestrel/file_functions.hpp"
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
    input_file_path();
    input_file_descriptor = {kestrel::io::open_binary_file_and_get_descriptor("/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50")};
    mapped_input_file = {kestrel::io::mmap_extracted_binary_file(input_file_descriptor)};
    input_file_size = {kestrel::io::get_binary_file_size(input_file_descriptor)};
    input_file_total_messages_count = {kestrel::io::parse_mmap_file_and_get_total_messages_count(input_file_descriptor)};
    if (bytes_flag && parsing_end_value > input_file_size || bytes_flag && parsing_end_value < 12 || !bytes_flag && parsing_end_value > input_file_total_messages_count || !bytes_flag && parsing_end_value < 1)
        throw std::invalid_argument("Parsing end value outside acceptable input range");
    new_valid_ITCH_file_size = 0;
    new_valid_ITCH_file_descriptor = -1;
}

bool ITCH_Head::check_new_valid_file_not_empty() {
    if (std::filesystem::exists(new_valid_file_path) && !std::filesystem::is_empty(new_valid_file_path)) {
        return true;
    }
    return false;
}

kestrel::io::Error_codes ITCH_Head::parse_input_file_by_messages(std::ofstream& ofs) {
    uint16_t message_length_value = {0};
    auto first_byte_mapped_file = mapped_input_file[0];
    auto second_byte_mapped_file = mapped_input_file[0];
    uint32_t message_count{};
    size_t i = 0;

    for (size_t j=0; j<parsing_end_value; ++j) {
        if (message_count == parsing_end_value)
            return kestrel::io::Error_codes::None;

        size_t first_byte_mapped_file_index = i + message_length_value;
        size_t second_byte_mapped_file_index = i + message_length_value + 1;
        first_byte_mapped_file = mapped_input_file[first_byte_mapped_file_index];
        second_byte_mapped_file = mapped_input_file[second_byte_mapped_file_index];

        std::uint8_t temp_buffer[2] = {
            static_cast<uint8_t>(first_byte_mapped_file),
            static_cast<uint8_t>(second_byte_mapped_file)
        };
        message_length_value = kestrel::io::decode_big_endian_message_length(temp_buffer);
        if (kestrel::io::write_message_to_new_file(&mapped_input_file[first_byte_mapped_file_index], 2+message_length_value, ofs) == kestrel::io::Error_codes::None) {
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
    auto first_byte_mapped_file = mapped_input_file[0];
    auto second_byte_mapped_file = mapped_input_file[0];
    uint64_t total_bytes_parsed{};
    uint64_t expected_total_bytes_parsed{};
    size_t i = 0;
    for (size_t j=0; j <= parsing_end_value; ++j) {
        size_t first_byte_mapped_file_index = i + message_length_value;
        size_t second_byte_mapped_file_index = i + message_length_value + 1;
        first_byte_mapped_file = mapped_input_file[first_byte_mapped_file_index];
        second_byte_mapped_file = mapped_input_file[second_byte_mapped_file_index];

        std::uint8_t temp_buffer[2] = {
            static_cast<uint8_t>(first_byte_mapped_file),
            static_cast<uint8_t>(second_byte_mapped_file)
        };

        message_length_value = kestrel::io::decode_big_endian_message_length(temp_buffer);
        expected_total_bytes_parsed += (message_length_value + 2);
        if (expected_total_bytes_parsed > parsing_end_value)
            return kestrel::io::Error_codes::None;
        if(kestrel::io::write_message_to_new_file(&mapped_input_file[first_byte_mapped_file_index], message_length_value+2, ofs) == kestrel::io::Error_codes::None) {
            total_bytes_parsed = expected_total_bytes_parsed;
            i = second_byte_mapped_file_index + 1;
            continue;
        }
        return kestrel::io::Error_codes::IO_Error;
    }
    return kestrel::io::Error_codes::None;
}

bool ITCH_Head::parse_input_file() {
    const std::filesystem::path input_file_path = "/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50.bin";
    std::ifstream ifs(input_file_path, std::ios_base::binary);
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

ITCH_Head::~ITCH_Head() {
    int unmapping_result {munmap(mapped_input_file, input_file_size)};
    assert(unmapping_result == 0 && "Memory mapping unsuccessful \n");
    close(input_file_descriptor);
}

} // kestrel::itch_head
