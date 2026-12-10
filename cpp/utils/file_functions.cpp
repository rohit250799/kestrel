#include <cassert>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <iostream>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <unistd.h>
#include "include/kestrel/file_functions.hpp"
#include "kestrel/Errorcode.h"
#include "kestrel/file_functions.hpp"

namespace kestrel::io {

int open_binary_file_and_get_descriptor(const char* binary_file_path="/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50") {
    int fd = open(binary_file_path, O_RDONLY);
    if (fd == -1) {
        throw kestrel::io::Error_codes::IO_Error;
        std::cerr << "Error opening file" << errno << " \n";
    }
    return fd;
}

off_t get_binary_file_size(int fd) {
    if (fd == -1) {
        throw kestrel::io::Error_codes::IO_Error;
        std::cerr << "Error opening file" << errno << " \n";
    }
    struct stat sb;
    if (fstat(fd, &sb) == -1) {
        throw kestrel::io::Error_codes::IO_Error;
    }
    return sb.st_size;
}

char* mmap_extracted_binary_file(int fd) {
    assert(fd != -1);
    long binary_file_size = get_binary_file_size(fd);
    assert(binary_file_size > 0);
    char* addr = static_cast<char*>(mmap(NULL, binary_file_size, PROT_READ, MAP_PRIVATE | MAP_NORESERVE, fd, 0));
    if (addr == MAP_FAILED) {
        close(fd);
        throw kestrel::io::Error_codes::System_Error;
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

} // namespace kestrel::io
