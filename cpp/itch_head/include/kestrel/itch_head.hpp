#include "kestrel/Errorcode.h"
#include "kestrel/memory_mapped_region.hpp"
#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <sys/mman.h>

namespace kestrel::itch_head {

class ITCH_Head {
    public:
    ITCH_Head(const bool flag, const uint64_t iteration_end_value);
    ~ITCH_Head();
    kestrel::io::Error_codes parse_input_file_by_messages(std::ofstream& ofs);
    kestrel::io::Error_codes parse_input_file_by_bytes(std::ofstream& ofs);
    bool parse_input_file();
    bool process_market_data(const char* filepath="/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50.bin") noexcept;
    bool check_new_valid_file_not_empty();
    const std::filesystem::path& get_new_valid_file_path();
    void check_validity_of_constructor_args(const bool flag, uint64_t iteration_end_value);
    std::size_t get_input_file_size() noexcept;
    
    private:
    static inline const std::filesystem::path new_valid_file_path="/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50_new_valid_itch_head.bin";
    static const std::filesystem::path& input_file_path() {
        static const std::filesystem::path path="/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50.bin";
        return path;
    }
    const std::byte* mapped_memory_region_;
    const std::byte* mapped_memory_region_end_;
    kestrel::io::MemoryMappedRegion region_{};
    std::size_t input_file_size_;
    off_t new_valid_ITCH_file_size;
    const uint64_t parsing_end_value;    // represents N in the CLI arg
    uint64_t successful_flag_ops_count;
    uint32_t input_file_total_messages_count{};
    int input_file_descriptor;
    int new_valid_ITCH_file_descriptor;
    const bool bytes_flag; // represents --bytes if true, else --msgs
    
};

} // kestrel::itch_head
