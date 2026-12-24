#include "kestrel/Errorcode.h"
#include "kestrel/memory_mapped_region.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <map>
#include <string>
#include <sys/types.h>
#include <filesystem>
#include <vector>

namespace kestrel::itch_filter {

bool check_if_filtered_file_exists(const std::filesystem::path f);

class ITCH_Filter {
    public:
    ITCH_Filter();
    ~ITCH_Filter();
    std::map<uint64_t, uint16_t>& get_universe_stock_locate_map();
    kestrel::io::Error_codes parse_mmap_unfiltered_binary_file();
    void build_universe_to_locate_mapping(const uint64_t& decoded_stock_value, const uint16_t& stock_locate_value);
    uint32_t get_SRH_messages_count();
    bool create_an_empty_binary_file_for_filtered_data();
    bool write_message_to_filtered_binary_file(char* message_start, uint16_t message_length, std::ofstream& ofs);
    bool check_if_stock_locate_maps_to_universe(const uint16_t& stock_locate);
    bool check_decoded_stock_existence_in_universe(uint64_t stock_value);
    bool load_filtered_file_into_buffer(const std::filesystem::path filtered_file_path, int fd);
    int get_unfiltered_file_descriptor();
    void write_all_universe_stock_messages_to_filtered_file();
    std::vector<uint8_t>& get_filtered_file_buffer();
    std::array<uint8_t, 65536>& get_valid_stock_locate_codes_array();

    private:
    kestrel::io::MemoryMappedRegion region_{};
    std::map<uint64_t, uint16_t> universe_stock_locate_map;
    std::vector<uint8_t> filtered_file_buffer;
    static inline const std::filesystem::path filtered_file_path="/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50_filtered.bin";
    static const std::filesystem::path& unfiltered_file_path() {
        static const std::filesystem::path path = "/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50.bin";
        return path;
    }
    std::array<uint8_t, 65536> valid_stock_locate_codes_array;
    uint32_t SRH_messages_count;
    size_t filtered_binary_file_size;
    size_t input_file_size_;
    const std::byte* mapped_memory_region_;
    uint8_t count {};
};

} // kestrel::itch_filter
