#ifndef KESTREL_UTILS_MEMORY_MAPPED_REGION_H
#define KESTREL_UTILS_MEMORY_MAPPED_REGION_H

#include "kestrel/file_descriptor_wrapper.hpp"
#include <cstddef>
#include <unistd.h>
#include <span>
#include <cstdint>

namespace kestrel::io {

class MemoryMappedRegion {
    public:
    MemoryMappedRegion();
    ~MemoryMappedRegion();
    [[nodiscard]] std::span<std::byte> view() const noexcept { return {mapped_memory_region_, static_cast<std::size_t>(input_file_size_)}; }
    uint32_t parse_mmap_file_and_get_total_messages_count();

    private:
    std::byte* mapped_memory_region_{nullptr};
    size_t input_file_size_{0};
};

} // kestrel::io

#endif
