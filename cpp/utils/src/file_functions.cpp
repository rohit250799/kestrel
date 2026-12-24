#include <cassert>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <ios>
#include <iostream>
#include <filesystem>
#include <stdexcept>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <system_error>
#include <unistd.h>
#include <vector>
#include "kestrel/Errorcode.h"
#include "kestrel/file_functions.hpp"

namespace kestrel::io {

uint16_t decode_big_endian_message_length(const uint8_t* ptr) {
    return (static_cast<uint16_t>(ptr[0]) << 8 | static_cast<uint16_t>(ptr[1]));
}

uint16_t get_little_endian_stock_locate_value(const uint8_t *ptr) {
    return decode_big_endian_message_length(ptr);
}

std::uint64_t decode_stock_value(const uint8_t* ptr) {
    std::uint64_t message_stock = 0;
    std::memcpy(&message_stock, ptr, sizeof(message_stock));
    return message_stock;
}

int open_binary_file_and_get_descriptor(const char* binary_file_path) noexcept {
    int fd = open(binary_file_path, O_RDONLY);
    return fd;
}

uint32_t parse_input_file_and_get_total_messages_count() {
    const std::filesystem::path new_valid_file_path="/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50_new_valid_itch_head.bin";
    const auto new_valid_file_size {std::filesystem::file_size(new_valid_file_path)};

    if (new_valid_file_size <= 0)
        return 0;

    std::vector<uint8_t> valid_file_buffer(static_cast<std::size_t>(new_valid_file_size));
    std::ifstream ifs(new_valid_file_path, std::ios_base::binary);
    if (!ifs)
        return 0;

    if (!valid_file_buffer.empty()) {
        ifs.read(reinterpret_cast<char*>(valid_file_buffer.data()), valid_file_buffer.size());
        if (!ifs)
            return 0;
    }

    uint32_t total_messages_count = 0;
    const uint8_t* current = valid_file_buffer.data();
    const uint8_t* end = current + valid_file_buffer.size();
    constexpr std::size_t length_prefix_size = sizeof(uint16_t);
    while (current < end) {
        const uint16_t current_message_length = decode_big_endian_message_length(current);
        const size_t total_stride = length_prefix_size + current_message_length;
        if (static_cast<std::size_t>(end - current) < total_stride) {
            std::cerr << "Truncated message payload\n";
            break;
        }
        total_messages_count += 1;
        current += total_stride;
    }
    return total_messages_count;
}

void print_map(std::string_view comment, const std::map<uint64_t, uint16_t>& universe_map) {
    std::cout << comment << " \n";
    for (const auto& [key, value] : universe_map)
        std::cout << '[' << key << "] = " << value << "; ";
    std::cout << " \n";
    return;
}

void print_only_valid_elements_array(const std::array<uint8_t, 65536>& stock_locate_codes_array) {
    for (size_t i = 0; i < 65536; ++i) {
        if (stock_locate_codes_array[i] != 0XFF)
            std::cout << " index: " << i << " \n";
    }
    return;
}

bool message_is_valid_length(uint16_t msg_length_value) {
    static constexpr auto validTable = createValidLengthTable();
    return msg_length_value <= MAX_MSG_LEN && validTable[msg_length_value];
}

Error_codes write_message_to_new_file(const char *message_start, uint16_t message_length, std::ofstream &ofs) {
    if (!ofs)
        throw std::system_error(errno, std::generic_category(), "Problem with output stream");
    ofs.write(message_start, message_length);
    if (!ofs)
        return kestrel::io::Error_codes::IO_Error;
    return kestrel::io::Error_codes::None;
}

} // namespace kestrel::io
