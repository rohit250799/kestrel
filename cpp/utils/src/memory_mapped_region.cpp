#include "kestrel/memory_mapped_region.hpp"
#include "kestrel/file_functions.hpp"
#include <cassert>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <sys/mman.h>
#include <system_error>

namespace kestrel::io {

MemoryMappedRegion::MemoryMappedRegion() {
    kestrel::io::FileProperties fp{};
    input_file_size_ = fp.get_file_size();

    mapped_memory_region_ = static_cast<std::byte*>(mmap(nullptr, input_file_size_, PROT_READ, MAP_POPULATE | MAP_PRIVATE, fp.get_file_descriptor(), 0));
    if (mapped_memory_region_ == MAP_FAILED)
        throw std::system_error(errno, std::generic_category(), "Failed to mmap file \n");

    std::span<const std::byte> mapped_file_view{mapped_memory_region_, input_file_size_};
}

MemoryMappedRegion::~MemoryMappedRegion() {
    auto unmapping_result {munmap(static_cast<void*>(mapped_memory_region_), input_file_size_)};
    assert(unmapping_result == 0 && "Unmapping failed.. \n");
}

uint32_t MemoryMappedRegion::parse_mmap_file_and_get_total_messages_count() {
    uint32_t total_messages_count = 0;
    std::size_t offset = 0;

    while (offset + 2 <= input_file_size_) {
        std::uint8_t length_bytes[2] = {
            static_cast<std::uint8_t>(mapped_memory_region_[offset]),
            static_cast<std::uint8_t>(mapped_memory_region_[offset + 1])
        };

        uint16_t payload_length = kestrel::io::decode_big_endian_message_length(length_bytes);

        if (offset + 2 + payload_length > input_file_size_)
            break;
        total_messages_count += 1;
        offset += 2 + payload_length; // Advance past the 2-byte header + payload
    }

    return total_messages_count;
}

} // kestrel::io
