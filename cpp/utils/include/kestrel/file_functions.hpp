#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <string_view>
#include <sys/types.h>
#include <type_traits>
#include <algorithm>

#pragma once

namespace kestrel::io {
    
int open_binary_file_and_get_descriptor(const char* binary_file_path);
off_t get_binary_file_size(int fd);
char* mmap_extracted_binary_file(int fd);
uint16_t decode_big_endian_message_length(const uint8_t* ptr);
void print_map(std::string_view comment, const std::map<uint64_t, uint16_t>& universe_map);

constexpr std::array<char, 8> make_padded_symbols_for_map_universe(std::string_view sv) {
    std::array<char, 8> arr{' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
    for(size_t i=0; i<sv.size() && i<8; ++i) {
        arr[i] = sv[i];
    }
    return arr;
}

constexpr uint64_t convert_padded_symbol_array_to_key(std::string_view sv) {
    return std::bit_cast<uint64_t>(make_padded_symbols_for_map_universe(sv));
}

constexpr std::array<uint64_t, 20> symbols_universe_packed_keys = {
    convert_padded_symbol_array_to_key("AAPL"),
    convert_padded_symbol_array_to_key("MSFT"),
    convert_padded_symbol_array_to_key("AMZN"),
    convert_padded_symbol_array_to_key("GOOGL"),
    convert_padded_symbol_array_to_key("FB"),
    convert_padded_symbol_array_to_key("NVDA"),
    convert_padded_symbol_array_to_key("INTC"),
    convert_padded_symbol_array_to_key("CSCO"),
    convert_padded_symbol_array_to_key("CMCSA"),
    convert_padded_symbol_array_to_key("PEP"),
    convert_padded_symbol_array_to_key("ADBE"),
    convert_padded_symbol_array_to_key("NFLX"),
    convert_padded_symbol_array_to_key("TSLA"),
    convert_padded_symbol_array_to_key("QQQ"),
    convert_padded_symbol_array_to_key("AMD"),
    convert_padded_symbol_array_to_key("MU"),
    convert_padded_symbol_array_to_key("SBUX"),
    convert_padded_symbol_array_to_key("COST"),
    convert_padded_symbol_array_to_key("PYPL"),
    convert_padded_symbol_array_to_key("AVGO")
};



template<typename T>
constexpr T byteswap(T value) noexcept {
    static_assert(std::has_unique_object_representations_v<T>, "T may not have padding bits");
    auto value_representation = std::bit_cast<std::array<std::byte, sizeof(T)>>(value);
    std::ranges::reverse(value_representation);
    return std::bit_cast<T>(value_representation);
}

template<typename T>
T read_big_endian(const uint8_t* buffer, std::size_t offset) {
    static_assert(std::is_integral_v<T>, "Type must be integral");
    T value{};
    
    std::memcpy(&value, buffer+offset, sizeof(T));
    if constexpr (std::endian::native == std::endian::little)
        value = byteswap(value);
    return value;
}

}