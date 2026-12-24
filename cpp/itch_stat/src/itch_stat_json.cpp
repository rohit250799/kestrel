#include "kestrel/itch_stat_json.hpp"
#include "kestrel/file_functions.hpp"
#include "kestrel/memory_mapped_region.hpp"
#include "kestrel/Errorcode.h"
#include <array>
#include <cassert>
#include <iostream>
#include <sstream>
#include <cstddef>
#include <cstdint>
#include <sys/select.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>

namespace kestrel::itch_stat_json {

const char* unfiltered_binary_file_path {"/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50"};

uint64_t decode_big_endian_message_timestamp(const uint8_t* ptr) {
    return (static_cast<uint64_t>(ptr[0]) << 40 | static_cast<uint64_t>(ptr[1]) << 32 | static_cast<uint64_t>(ptr[2]) << 24 | static_cast<uint64_t>(ptr[3]) << 16 | static_cast<uint64_t>(ptr[4]) << 8 | static_cast<uint64_t>(ptr[5]));
}

Itch_Stat_JSON::Itch_Stat_JSON() {
    const auto memory_span = region_.view();
    mapped_memory_region_ = memory_span.data();
    unfiltered_binary_file_size_ = memory_span.size();
    acceptable_message_length = {12, 39, 25, 20, 26, 35, 12, 28, 21, 32, 40, 31, 36, 23, 19, 44, 19, 50, 20, 48};
    total_anomalies_count = {0};
    total_messages = {0};
    first_timestamp.fill(0xFF);
    last_timestamp.fill(0x00);
    acceptable_message_types[6] = -1;
    acceptable_message_types[12] = -1;
    acceptable_message_types[19] = -1;
    acceptable_message_types[25] = -1;
    operational_halt_message_count = {0};
    total_bytes = {0};
}

uint32_t Itch_Stat_JSON::get_anomalies_count() {
    return total_anomalies_count;
}

uint32_t Itch_Stat_JSON::get_total_messages_count() {
    return total_messages;
}

uint16_t Itch_Stat_JSON::get_operational_halt_message_type_count() {
    return operational_halt_message_count;
}

std::array<uint16_t, 26>& Itch_Stat_JSON::get_acceptable_message_types_array() {
    return acceptable_message_types;
}

uint64_t Itch_Stat_JSON::get_total_bytes_count() {
    return total_bytes;
}

std::array<uint8_t, 6> Itch_Stat_JSON::get_first_timestamp() {
    return first_timestamp;
}

std::array<uint8_t, 6> Itch_Stat_JSON::get_last_timestamp() {
    return last_timestamp;
}

std::string Itch_Stat_JSON::convert_to_JSON(const Raw_data_for_json& raw_data) const {
    std::ostringstream oss;
    assert(!raw_data.existing_message_frequencies_raw.empty() && "Assertion failed: Array is empty \n");
    oss << "{\n"
        << "  \"Total bytes\": " << raw_data.total_bytes << ",\n"
        << "  \"Total messages\": " << raw_data.total_messages << ",\n"
        << "  \"First timestamp\": " << raw_data.first_timestamp << ",\n"
        << "  \"Last timestamp\": " << raw_data.last_timestamp << ",\n"
        << "  \"Total anomaly count\": " << raw_data.total_anomalies_count << ",\n"
        << "  \"Add Order without MPID Attribution message\": " << raw_data.existing_message_frequencies_raw[0] << ",\n"
        << "  \"Broken Trade message: \": " << raw_data.existing_message_frequencies_raw[1] << ",\n"
        << "  \"Add order - order executed with price message: \": " << raw_data.existing_message_frequencies_raw[2] << ",\n"
        << "  \"Order delete message: \": " << raw_data.existing_message_frequencies_raw[3] << ",\n"
        << "  \"Add order - order executed message: \": " << raw_data.existing_message_frequencies_raw[4] << ",\n"
        << "  \"Add order - MPID Attribution message: \": " << raw_data.existing_message_frequencies_raw[5] << ",\n"
        << "  \"Stock Trading action message: \": " << raw_data.existing_message_frequencies_raw[7] << ",\n"
        << "  \"NOII message: \": " << raw_data.existing_message_frequencies_raw[8] << ",\n"
        << "  \"LULD Action collar message: \": " << raw_data.existing_message_frequencies_raw[9] << ",\n"
        << "  \"IPO Quoting Period update message: \": " << raw_data.existing_message_frequencies_raw[10] << ",\n"
        << "  \"Market participant position message: \": " << raw_data.existing_message_frequencies_raw[11] << ",\n"
        << "  \"Retail interest message: \": " << raw_data.existing_message_frequencies_raw[13] << ",\n"
        << "  \"Direct Listing with Capital Raise message: \": " << raw_data.existing_message_frequencies_raw[14] << ",\n"
        << "  \"Trade message: \": " << raw_data.existing_message_frequencies_raw[15] << ",\n"
        << "  \"Cross Trade message: \": " << raw_data.existing_message_frequencies_raw[16] << ",\n"
        << "  \"Stock Directory message: \": " << raw_data.existing_message_frequencies_raw[17] << ",\n"
        << "  \"System Event message: \": " << raw_data.existing_message_frequencies_raw[18] << ",\n"
        << "  \"Order replace message: \": " << raw_data.existing_message_frequencies_raw[20] << ",\n"
        << "  \"MWCB Decline level message: \": " << raw_data.existing_message_frequencies_raw[21] << ",\n"
        << "  \"MWCB status message: \": " << raw_data.existing_message_frequencies_raw[22] << ",\n"
        << "  \"Order cancel message: \": " << raw_data.existing_message_frequencies_raw[23] << ",\n"
        << "  \"Regular SHO Short sale price Test restricted Indicator message: \": " << raw_data.existing_message_frequencies_raw[24] << ",\n"
        << "  \"Total operational halt messages count\": " << raw_data.operational_halt_message_count << ",\n"
        << "}";

    std::cout << oss.str();
    return oss.str();
}

void Itch_Stat_JSON::parse_mmap_binary_file() {

    uint16_t message_length_value {0};
    uint64_t message_timestamp_value {0};
    auto first_timestamp = decode_big_endian_message_timestamp(get_first_timestamp().data());
    auto last_timestamp = decode_big_endian_message_timestamp(get_last_timestamp().data());
    uint32_t total_anomalies_count = get_anomalies_count();
    uint32_t total_messages_count = get_total_messages_count();
    uint16_t operational_halt_message_count = get_operational_halt_message_type_count();
    std::array<uint16_t, 26>& acceptable_message_types_array = get_acceptable_message_types_array();
    uint64_t total_bytes = get_total_bytes_count();
    auto first_byte_mapped_file = mapped_memory_region_[0];
    auto second_byte_mapped_file = mapped_memory_region_[1];

    auto eighth_byte_mapped_file = mapped_memory_region_[7];
    auto ninth_byte_mapped_file = mapped_memory_region_[8];
    auto tenth_byte_mapped_file = mapped_memory_region_[9];
    auto eleventh_byte_mapped_file = mapped_memory_region_[10];
    auto twelveth_byte_mapped_file = mapped_memory_region_[11];
    auto thirteenth_byte_mapped_file = mapped_memory_region_[12];

    for(std::size_t i = 0; i < unfiltered_binary_file_size_; ) {
        size_t first_byte_mapped_file_index = i + message_length_value;
        size_t second_byte_mapped_file_index = i + message_length_value + 1;
        size_t eighth_byte_mapped_file_index = second_byte_mapped_file_index + 6;
        size_t ninth_byte_mapped_file_index = eighth_byte_mapped_file_index + 1;
        size_t tenth_byte_mapped_file_index = ninth_byte_mapped_file_index + 1;
        size_t eleventh_byte_mapped_file_index = tenth_byte_mapped_file_index + 1;
        size_t twelveth_byte_mapped_file_index = eleventh_byte_mapped_file_index + 1;
        size_t thirteenth_byte_mapped_file_index = twelveth_byte_mapped_file_index + 1;
        first_byte_mapped_file = mapped_memory_region_[first_byte_mapped_file_index];
        second_byte_mapped_file = mapped_memory_region_[second_byte_mapped_file_index];

        std::uint8_t temp_buffer[2] = {
            static_cast<uint8_t>(first_byte_mapped_file),
            static_cast<uint8_t>(second_byte_mapped_file)
        };
        message_length_value = kestrel::io::decode_big_endian_message_length(temp_buffer);

        std::array<uint8_t, 6> current_message_timestamp = {
            static_cast<uint8_t>(eighth_byte_mapped_file),
            static_cast<uint8_t>(ninth_byte_mapped_file),
            static_cast<uint8_t>(tenth_byte_mapped_file),
            static_cast<uint8_t>(eleventh_byte_mapped_file),
            static_cast<uint8_t>(twelveth_byte_mapped_file),
            static_cast<uint8_t>(thirteenth_byte_mapped_file)
        };
        message_timestamp_value = decode_big_endian_message_timestamp(current_message_timestamp.data());

        if (message_timestamp_value < first_timestamp)
            first_timestamp = message_timestamp_value;
        if (message_timestamp_value > last_timestamp)
            last_timestamp = message_timestamp_value;
        eighth_byte_mapped_file = mapped_memory_region_[eighth_byte_mapped_file_index];
        ninth_byte_mapped_file = mapped_memory_region_[ninth_byte_mapped_file_index];
        tenth_byte_mapped_file = mapped_memory_region_[tenth_byte_mapped_file_index];
        eleventh_byte_mapped_file = mapped_memory_region_[eleventh_byte_mapped_file_index];
        twelveth_byte_mapped_file = mapped_memory_region_[twelveth_byte_mapped_file_index];
        thirteenth_byte_mapped_file = mapped_memory_region_[thirteenth_byte_mapped_file_index];

        if (!acceptable_message_length.contains(message_length_value)) {
            total_anomalies_count += 1;
            total_messages_count += 1;
            total_bytes += message_length_value;
            i = second_byte_mapped_file_index + 1;
            continue;
        }
        // valid length, so now check which message type based on the first character (first byte of every message body)
        auto message_body_first_byte = mapped_memory_region_[second_byte_mapped_file_index + 1];
        const auto message_type {std::to_integer<unsigned char>(message_body_first_byte)};
        if (message_type == 'h') {
            operational_halt_message_count += 1;
            total_messages_count += 1;
            total_bytes += message_length_value;
            i = second_byte_mapped_file_index + 1;
            continue;
        }

        int message_body_first_byte_int {message_type - 'A'};
        if ((message_body_first_byte_int >= 0 && message_body_first_byte_int <= 25) && (acceptable_message_types_array[message_body_first_byte_int] != -1)) {
            acceptable_message_types_array[message_body_first_byte_int] += 1;
            total_messages_count += 1;
            total_bytes += message_length_value;
            i = second_byte_mapped_file_index + 1;
            continue;
        }
        // if it reaches this part - it means that the message length was valid but message type not found. So, its an anomaly
        total_anomalies_count += 1;
        total_messages_count += 1;
        total_bytes += message_length_value;
        i = second_byte_mapped_file_index + 1;
    }
    assert(first_timestamp < last_timestamp && "Assertion failed: Last timestamp smaller than first timestamp \n");
    Raw_data_for_json raw_data {acceptable_message_types_array, first_timestamp, last_timestamp, total_bytes, total_anomalies_count, total_messages_count, operational_halt_message_count};
    convert_to_JSON(raw_data);
    return;
}

Itch_Stat_JSON::~Itch_Stat_JSON() {
    // int unmapping_result {munmap(mapped_unfiltered_file, unfiltered_binary_file_size)};
    // assert(unmapping_result == 0 && "Memory unmap not succcesful.. \n");
    // close(fd);
}

}
