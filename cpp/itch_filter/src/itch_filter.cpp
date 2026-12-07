#include "kestrel/itch_filter.hpp"
#include "kestrel/file_functions.hpp"
#include "kestrel/Errorcode.h"
#include <array>
#include <cassert>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <sys/mman.h>
#include <sys/types.h>
#include <iostream>
#include <unistd.h>
#include <vector>

namespace kestrel::itch_filter {

template<typename T>
char* as_bytes(T& i) {
    return static_cast<char*>(&i);
}

bool check_if_filtered_file_exists(const std::filesystem::path f) {
    if (exists(f))
        return true;
    return false;
}

std::map<uint64_t, uint16_t>& ITCH_Filter::get_universe_stock_locate_map() {
    return universe_stock_locate_map;
}

std::array<uint8_t, 65536>& ITCH_Filter::get_valid_stock_locate_codes_array() {
    return valid_stock_locate_codes_array;
}

int ITCH_Filter::get_unfiltered_file_descriptor() {
    return unfiltered_file_descriptor;
}

ITCH_Filter::ITCH_Filter() {
    unfiltered_file_path();
    unfiltered_file_descriptor = {kestrel::io::open_binary_file_and_get_descriptor("/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50")};
    assert(unfiltered_file_descriptor != -1);
    try {
        mapped_unfiltered_file = kestrel::io::mmap_extracted_binary_file(unfiltered_file_descriptor);
        unfiltered_binary_file_size = kestrel::io::get_binary_file_size(unfiltered_file_descriptor);
    } catch (kestrel::io::Error_codes& e) {
        close(unfiltered_file_descriptor);
        std::cerr << "Cannot mmap file for ITCH filter.. \n";
    }

    filtered_file_descriptor = -1;
    filtered_binary_file_size = 0;
    auto symbols_universe_map_keys_array = io::symbols_universe_packed_keys;
    universe_stock_locate_map = {
        {symbols_universe_map_keys_array[0], 0},
        {symbols_universe_map_keys_array[1], 0},
        {symbols_universe_map_keys_array[2], 0},
        {symbols_universe_map_keys_array[3], 0},
        {symbols_universe_map_keys_array[4], 0},
        {symbols_universe_map_keys_array[5], 0},
        {symbols_universe_map_keys_array[6], 0},
        {symbols_universe_map_keys_array[7], 0},
        {symbols_universe_map_keys_array[8], 0},
        {symbols_universe_map_keys_array[9], 0},
        {symbols_universe_map_keys_array[10], 0},
        {symbols_universe_map_keys_array[11], 0},
        {symbols_universe_map_keys_array[12], 0},
        {symbols_universe_map_keys_array[13], 0},
        {symbols_universe_map_keys_array[14], 0},
        {symbols_universe_map_keys_array[15], 0},
        {symbols_universe_map_keys_array[16], 0},
        {symbols_universe_map_keys_array[17], 0},
        {symbols_universe_map_keys_array[18], 0},
        {symbols_universe_map_keys_array[19], 0}
    };
    valid_stock_locate_codes_array.fill(0XFF);
    SRH_messages_count = {0};
}

std::uint64_t ITCH_Filter::decode_stock_value(const uint8_t& forteenth_byte_mapped_file, const uint8_t& fifteenth_byte_mapped_file,
    const uint8_t& sixteenth_byte_mapped_file, const uint8_t seventeenth_byte_mapped_file, const uint8_t& eighteenth_byte_mapped_file,
    const uint8_t& nineteenth_byte_mapped_file, const uint8_t& twentieth_byte_mapped_file, const uint8_t& twentyfirst_byte_mapped_file) {

    std::uint8_t stock_temp_buffer[8] = {
        static_cast<uint8_t>(forteenth_byte_mapped_file),
        static_cast<uint8_t>(fifteenth_byte_mapped_file),
        static_cast<uint8_t>(sixteenth_byte_mapped_file),
        static_cast<uint8_t>(seventeenth_byte_mapped_file),
        static_cast<uint8_t>(eighteenth_byte_mapped_file),
        static_cast<uint8_t>(nineteenth_byte_mapped_file),
        static_cast<uint8_t>(twentieth_byte_mapped_file),
        static_cast<uint8_t>(twentyfirst_byte_mapped_file),
    };
    std::uint64_t message_stock = 0;
    std::memcpy(&message_stock, stock_temp_buffer, sizeof(message_stock));
    return message_stock;
}

bool ITCH_Filter::check_decoded_stock_existence_in_universe(uint64_t stock_value){
    if (universe_stock_locate_map.contains(stock_value))
        return true;
    return false;
}


uint32_t ITCH_Filter::get_SRH_messages_count() {
    return SRH_messages_count;
}

std::vector<uint8_t>& ITCH_Filter::get_filtered_file_buffer() {
    return filtered_file_buffer;
}

bool ITCH_Filter::write_message_to_filtered_binary_file(char* message_start, uint16_t message_length, std::ofstream& ofs) {
    if (!ofs){
        std::cerr << errno;
        throw kestrel::io::Error_codes::IO_Error;
        return false;
    }
    ofs.write(message_start, message_length);
    
    if (!ofs) {
        std::cerr << "Stream error during write: " << std::strerror(errno) << " \n";
        throw kestrel::io::Error_codes::IO_Error;
        return false;
    }
    return true;
}

uint64_t pack_symbol_for_map_key(std::array<char, 8>& sym) {
    uint64_t result;
    std::memcpy(&result, sym.data(), 8);
    return result;
};

uint16_t ITCH_Filter::get_little_endian_stock_locate_value(const uint8_t& message_body_second_byte, const uint8_t& message_body_third_byte) {
    std::uint8_t locate_temp_buffer[2] = {
        static_cast<uint8_t>(message_body_second_byte),
        static_cast<uint8_t>(message_body_third_byte)
    };
    uint16_t stock_locate_value = kestrel::io::decode_big_endian_message_length(locate_temp_buffer);
    return stock_locate_value;
}

void ITCH_Filter::build_universe_to_locate_mapping(const uint64_t& decoded_stock_value, const uint16_t& stock_locate_value) {
    universe_stock_locate_map[decoded_stock_value] = stock_locate_value;
    return;
}

bool ITCH_Filter::check_if_stock_locate_maps_to_universe(const uint16_t& stock_locate_code) {
    if (valid_stock_locate_codes_array[stock_locate_code] != 0XFF)
        return true;
    return false;
}

void ITCH_Filter::parse_mmap_unfiltered_binary_file() {
    SRH_messages_count = get_SRH_messages_count();
    uint16_t message_length_value {0};
    auto first_byte_mapped_file = mapped_unfiltered_file[0];
    auto second_byte_mapped_file = mapped_unfiltered_file[1];
    const std::filesystem::path unfiltered_file_path = "/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50.bin";

    std::ifstream ifs(unfiltered_file_path, std::ios_base::binary);
    std::ofstream ofs(filtered_file_path, std::ios_base::binary);
    std::filesystem::permissions(filtered_file_path, std::filesystem::perms::owner_write, std::filesystem::perm_options::add);

    for(std::size_t i = 0; i < unfiltered_binary_file_size; ) {
        size_t first_byte_mapped_file_index = i + message_length_value;
        size_t second_byte_mapped_file_index = i + message_length_value + 1;
        first_byte_mapped_file = mapped_unfiltered_file[first_byte_mapped_file_index];
        second_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index];

        std::uint8_t temp_buffer[2] = {
            static_cast<uint8_t>(first_byte_mapped_file),
            static_cast<uint8_t>(second_byte_mapped_file)
        };
        message_length_value = kestrel::io::decode_big_endian_message_length(temp_buffer);

        if (kestrel::io::message_is_valid_length(message_length_value)) {
            auto message_body_first_byte = mapped_unfiltered_file[second_byte_mapped_file_index + 1];
            auto message_body_second_byte = mapped_unfiltered_file[second_byte_mapped_file_index+2]; //for stock locate codes
            auto message_body_third_byte = mapped_unfiltered_file[second_byte_mapped_file_index+3];
            uint16_t stock_locate_value = 0;
            stock_locate_value = get_little_endian_stock_locate_value(message_body_second_byte, message_body_third_byte);

            if (message_body_first_byte == 'R') {
                auto forteenth_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index+12];
                auto fifteenth_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index+13];
                auto sixteenth_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index+14];
                auto seventeenth_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index+15];
                auto eighteenth_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index+16];
                auto nineteenth_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index+17];
                auto twentieth_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index+18];
                auto twentyfirst_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index+19];

                uint64_t decoded_stock_value = decode_stock_value(forteenth_byte_mapped_file, fifteenth_byte_mapped_file, sixteenth_byte_mapped_file,
                    seventeenth_byte_mapped_file, eighteenth_byte_mapped_file, nineteenth_byte_mapped_file, twentieth_byte_mapped_file, twentyfirst_byte_mapped_file);
                bool decoded_stock_existence_in_universe = check_decoded_stock_existence_in_universe(decoded_stock_value);
                if (decoded_stock_existence_in_universe) {
                    build_universe_to_locate_mapping(decoded_stock_value, stock_locate_value);
                    valid_stock_locate_codes_array[stock_locate_value] = count;
                    ++count;
                }
            }

            if (message_body_first_byte == 'S' || message_body_first_byte == 'H' || message_body_first_byte == 'R') {
                SRH_messages_count += 1;
                try {
                    write_message_to_filtered_binary_file(&mapped_unfiltered_file[i], message_length_value, ofs);
                } catch(kestrel::io::Error_codes& e) {
                    std::cerr << "Failed to write message to binary file: " << errno << " \n";
                }
                i = second_byte_mapped_file_index + 1;
                continue;
            }

            if (check_if_stock_locate_maps_to_universe(stock_locate_value)) { // check if the stock locate is present among the values or if the stock key (something wrong in this block causing excessive writes)
                try {
                    write_message_to_filtered_binary_file(&mapped_unfiltered_file[i], message_length_value, ofs);
                } catch(kestrel::io::Error_codes& e) {
                    std::cerr << "Failed to write message to binary file: " << errno << " \n";
                }
            }
            i = second_byte_mapped_file_index + 1;
            continue;
        }
        i = second_byte_mapped_file_index + 1;
    }
    return;
}

void ITCH_Filter::write_all_universe_stock_messages_to_filtered_file() {
    return;
}

bool ITCH_Filter::load_filtered_file_into_buffer(const std::filesystem::path filtered_file_path, int file_descriptor) {
    if (!check_if_filtered_file_exists(filtered_file_path))
        return false;
    filtered_file_descriptor = kestrel::io::open_binary_file_and_get_descriptor("/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50_filtered.bin");
    std::ifstream ifs(filtered_file_path, std::ios_base::binary);
    if (!ifs)
        return false;
    uint16_t message_length_value {0};
    filtered_file_buffer.reserve(filtered_binary_file_size);
    if(!ifs.read(reinterpret_cast<char*>(filtered_file_buffer.data()), filtered_binary_file_size))
        return false;
    return true;
}

bool ITCH_Filter::check_if_only_SRH_messages_in_filtered_file() {
    assert(check_if_filtered_file_exists(filtered_file_path) && "Filtered file does not exist \n");
    bool buffer_loading_result = load_filtered_file_into_buffer(filtered_file_path, filtered_file_descriptor);
    if (!buffer_loading_result) {
        std::cout << "Buffer empty! \n";
        return false;
    }
    uint16_t message_length_value {0};
    auto first_byte_vector = 0;
    auto second_byte_vector = 0;

    for (std::size_t i = 0; i < filtered_file_buffer.size(); ) {
        size_t first_byte_file_index = i + message_length_value;
        size_t second_byte_file_index = i + message_length_value + 1;
        first_byte_vector = filtered_file_buffer[first_byte_file_index];
        second_byte_vector = filtered_file_buffer[second_byte_file_index];
        std::uint8_t temp_buffer[2] = {
            static_cast<uint8_t>(first_byte_vector),
            static_cast<uint8_t>(second_byte_vector)
        };
        message_length_value = kestrel::io::decode_big_endian_message_length(temp_buffer);
        if (message_length_value != 12 || message_length_value != 39 || message_length_value != 25)
            return false;
        auto message_body_first_byte = filtered_file_buffer[second_byte_file_index + 1];
        int message_body_first_byte_int {message_body_first_byte - 'A'};
        if (message_body_first_byte_int != 12 || message_body_first_byte_int != 11 || message_body_first_byte_int != 17)
            return false;
        i = second_byte_file_index + 1;
        continue;
    }
    return true;
}

ITCH_Filter::~ITCH_Filter() {
    int unmapping_result {munmap(mapped_unfiltered_file, unfiltered_binary_file_size)};
    assert(unmapping_result == 0 && "Memory unmap not succcesful.. \n");
    close(filtered_file_descriptor);
    close(unfiltered_file_descriptor);

}

}
