#ifndef KESTREL_UTILS_FILE_FUNCTIONS_H_
#define KESTREL_UTILS_FILE_FUNCTIONS_H_

#include "kestrel/Errorcode.h"
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <map>
#include <string_view>
#include <sys/types.h>
#include <type_traits>
#include <algorithm>

#pragma once

namespace kestrel::io {

uint16_t decode_big_endian_message_length(const uint8_t* ptr);
void print_map(std::string_view comment, const std::map<uint64_t, uint16_t>& universe_map);
void print_only_valid_elements_array(const std::array<uint8_t, 65536>& stock_locate_codes_array);
uint32_t parse_input_file_and_get_total_messages_count();
uint16_t get_little_endian_stock_locate_value(const uint8_t* ptr);
std::uint64_t decode_stock_value(const uint8_t* ptr);
int open_binary_file_and_get_descriptor(const char* binary_file_path) noexcept;
size_t get_binary_file_size(int fd);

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

enum class ValidMsgType : uint8_t {
    System_Event_Message = 1,
    Stock_Directory_Message = 2,
    Stock_Trading_Action_Message = 3,
    Reg_SHO_Restriction_Message = 4,
    Market_Participant_Position_Message = 5,
    MWCB_Decline_Level_Message = 6,
    MWCB_Status_Message = 7,
    IPO_Quoting_Period_update_Message = 8,
    LULD_Action_Collar_Message = 9,
    Operation_halt_Message = 10,
    Add_Order_No_MPID_Attribution_Message = 11,
    Add_Order_with_MPID_Attribution_Message = 12,
    Add_Order_Order_Executed_Message = 13,
    Add_Order_Order_Executed_with_Price_Message = 14,
    Order_Cancel_Message = 15,
    Order_Delete_Message = 16,
    Order_Replace_Message = 17,
    Trade_Message = 18,
    Cross_Trade_Message = 19,
    Broken_Trade_Message = 20,
    NOII_Message = 21,
    Retail_Interest_Message = 22,
    Direct_Listing_with_Capital_Raise_Message = 23
};

constexpr std::size_t MAX_MSG_LEN = 50;

constexpr std::array<bool, MAX_MSG_LEN+1> createValidLengthTable() {
    std::array<bool, MAX_MSG_LEN+1> table{};
    constexpr std::size_t validLengths[] = {
        12, 39, 25, 26, 28, 21, 31, 36, 23, 35, 44, 40, 19, 50, 20, 48
    };

    for (std::size_t len : validLengths) {
        if (len <=MAX_MSG_LEN)
            table[len] = true;
    }
    return table;
}

bool message_is_valid_length(uint16_t msg_length_value);
Error_codes write_message_to_new_file(const char* message_start, uint16_t message_length, std::ofstream& s);

} //kestrel::io

#endif
