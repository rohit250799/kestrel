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
    void parse_mmap_unfiltered_binary_file();
    void build_universe_to_locate_mapping(const uint64_t& decoded_stock_value, const uint16_t& stock_locate_value);
    uint32_t get_SRH_messages_count();
    bool create_an_empty_binary_file_for_filtered_data();
    bool write_message_to_filtered_binary_file(char* message_start, uint16_t message_length, std::ofstream& ofs);
    bool check_if_stock_locate_maps_to_universe(const uint16_t& stock_locate);
    uint64_t decode_stock_value(const uint8_t& forteenth_byte_mapped_file, const uint8_t& fifteenth_byte_mapped_file, const uint8_t& sixteenth_byte_mapped_file,
        const uint8_t seventeenth_byte_mapped_file, const uint8_t& eighteenth_byte_mapped_file, const uint8_t& nineteenth_byte_mapped_file,
        const uint8_t& twentieth_byte_mapped_file, const uint8_t& twentyfirst_byte_mapped_file);
    bool check_decoded_stock_existence_in_universe(uint64_t stock_value);
    uint16_t get_little_endian_stock_locate_value(const uint8_t& message_body_second_byte, const uint8_t& message_body_third_byte);
    bool check_if_only_SRH_messages_in_filtered_file();
    bool load_filtered_file_into_buffer(const std::filesystem::path filtered_file_path, int fd);
    int get_unfiltered_file_descriptor();
    void write_all_universe_stock_messages_to_filtered_file();
    std::vector<uint8_t>& get_filtered_file_buffer();
    std::array<uint8_t, 65536>& get_valid_stock_locate_codes_array();

    private:
    std::map<uint64_t, uint16_t> universe_stock_locate_map;
    std::vector<uint8_t> filtered_file_buffer;
    static inline const std::filesystem::path filtered_file_path="/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50_filtered.bin";
    static const std::filesystem::path& unfiltered_file_path() {
        static const std::filesystem::path path = "/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50.bin";
        return path;
    }
    std::array<uint8_t, 65536> valid_stock_locate_codes_array;
    uint32_t SRH_messages_count;
    off_t filtered_binary_file_size;
    off_t unfiltered_binary_file_size;
    char* mapped_unfiltered_file;
    int filtered_file_descriptor;
    int unfiltered_file_descriptor;
    uint8_t count {};
};

} // kestrel::itch_filter
