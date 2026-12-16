#include <cassert>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <iostream>
#include <stdexcept>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <system_error>
#include <unistd.h>
#include "kestrel/file_functions.hpp"
#include "kestrel/Errorcode.h"
#include "kestrel/file_functions.hpp"

namespace kestrel::io {

int open_binary_file_and_get_descriptor(const char* binary_file_path) {
    int fd = open(binary_file_path, O_RDONLY);
    if (fd == -1)
        throw std::system_error(errno, std::generic_category(), "Failed to open file");
    return fd;
}

off_t get_binary_file_size(int fd) {
    struct stat sb;
    if (fstat(fd, &sb) == -1)
        throw std::system_error(errno, std::generic_category(), "Error in fstat");
    if (sb.st_size < 12)
        throw std::runtime_error("Binary file size cannot be < size of smallest message");
    return sb.st_size;
}

char* mmap_extracted_binary_file(int fd) {
    assert(fd != -1);
    long binary_file_size = get_binary_file_size(fd);
    assert(binary_file_size > 0);
    char* addr = static_cast<char*>(mmap(NULL, binary_file_size, PROT_READ, MAP_PRIVATE | MAP_NORESERVE, fd, 0));
    if (addr == MAP_FAILED) {
        close(fd);
        throw std::system_error(errno, std::generic_category(), "Failed to mmap file");
    }
    return addr;
}

uint16_t decode_big_endian_message_length(const uint8_t* ptr) {
    return (static_cast<uint16_t>(ptr[0]) << 8 | static_cast<uint16_t>(ptr[1]));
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

bool write_message_to_new_file(char *message_start, uint16_t message_length, std::ofstream &ofs) {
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

uint32_t parse_mmap_file_and_get_total_messages_count(int fd) {
    uint16_t message_length_value {0};
    uint64_t message_timestamp_value {0};
    uint32_t total_messages_count {};
    char* mapped_unfiltered_file = mmap_extracted_binary_file(fd);
    off_t unfiltered_binary_file_size = get_binary_file_size(fd);
    auto first_byte_mapped_file = mapped_unfiltered_file[0];
    auto second_byte_mapped_file = mapped_unfiltered_file[1];

    for (std::size_t i = 0; i < unfiltered_binary_file_size; ) {
        size_t first_byte_mapped_file_index = i + message_length_value;
        size_t second_byte_mapped_file_index = i + message_length_value + 1;
        first_byte_mapped_file = mapped_unfiltered_file[first_byte_mapped_file_index];
        second_byte_mapped_file = mapped_unfiltered_file[second_byte_mapped_file_index];

        std::uint8_t temp_buffer[2] = {
            static_cast<uint8_t>(first_byte_mapped_file),
            static_cast<uint8_t>(second_byte_mapped_file)
        };
        message_length_value = decode_big_endian_message_length(temp_buffer);
        total_messages_count += 1;
        i = second_byte_mapped_file_index + 1;
        continue;
    }
    return total_messages_count;
}

} // namespace kestrel::io
