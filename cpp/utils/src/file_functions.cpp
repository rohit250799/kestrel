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

Error_codes write_message_to_new_file(const char *message_start, uint16_t message_length, std::ofstream &ofs) {
    if (!ofs)
        throw std::system_error(errno, std::generic_category(), "Problem with output stream");
    ofs.write(message_start, message_length);
    if (!ofs)
        return kestrel::io::Error_codes::IO_Error;
    return kestrel::io::Error_codes::None;
}

uint32_t parse_mmap_file_and_get_total_messages_count(int fd) {
    off_t file_size = get_binary_file_size(fd);
    if (file_size <= 0)
        return 0;
    char* mapped_file = mmap_extracted_binary_file(fd);
    uint32_t total_messages_count = 0;
    std::size_t offset = 0;
    const auto total_bytes = static_cast<std::size_t>(file_size);

    while (offset + 2 <= total_bytes) {
        std::uint8_t length_bytes[2] = {
            static_cast<std::uint8_t>(mapped_file[offset]),
            static_cast<std::uint8_t>(mapped_file[offset + 1])
        };

        uint16_t payload_length = decode_big_endian_message_length(length_bytes);

        if (offset + 2 + payload_length > total_bytes)
            break;
        total_messages_count += 1;
        offset += 2 + payload_length; // Advance past the 2-byte header + payload
    }

    if (munmap(mapped_file, total_bytes) != 0) {
        std::cerr<< "Munmap failed \n";
    }

    return total_messages_count;
}


} // namespace kestrel::io
