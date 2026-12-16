#include "kestrel/itch_stat_json.hpp"
#include "kestrel/itch_filter.hpp"
#include "kestrel/file_functions.hpp"
#include "kestrel/itch_head.hpp"
#include <cerrno>
#include <cstdint>
#include <exception>
#include <iostream>
#include <cassert>
#include <map>
#include <string>
#include <string_view>
#include <system_error>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: ./app <modeA | modeB>\n";
        return 1;
    }

    std::string command = argv[1];

    if (command == "itch_stat") {
        try {
            kestrel::itch_stat_json::Itch_Stat_JSON my_itch_stat_json;
            int fd {kestrel::io::open_binary_file_and_get_descriptor("/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50")};
            my_itch_stat_json.parse_mmap_binary_file(fd);
        } catch(std::exception& e) {
            std::cerr << "Error: " << e.what() << " \n";
            return 1;
        }
        return 0;
    }

    if (command == "itch_filter") {
        kestrel::itch_filter::ITCH_Filter my_itch_filter;
        my_itch_filter.parse_mmap_unfiltered_binary_file();
        kestrel::io::print_map("Universe stock locate: ", my_itch_filter.get_universe_stock_locate_map());
        kestrel::io::print_only_valid_elements_array(my_itch_filter.get_valid_stock_locate_codes_array());
        auto filtering_result = my_itch_filter.check_if_only_SRH_messages_in_filtered_file();
        assert(filtering_result && "Only SRH messages present in the filtered file \n");
        std::cout << "All checks passed: only allowed types exist \n";
        return 0;
    }

    if (command == "itch_head") {
        std::string form_selection = argv[2];
        auto num = std::atoi(argv[3]);
        std::cout << "Form selected is: " << form_selection << " \n";
        std::cout << "N is: " << num << " \n";

        if (form_selection == "--msgs") {
            std::cout << "Copying messages into the new file \n";
            try {
                kestrel::itch_head::ITCH_Head my_itch_head(false, num);
                my_itch_head.parse_input_file();
            } catch (std::exception& e) {
                std::cerr << "Error: " << e.what() << " \n";
                return 1;
            }
            return 0;
        }
        else if(form_selection == "--bytes") {
            std::cout << "Copying bytes into the new file \n";
            try {
                kestrel::itch_head::ITCH_Head my_itch_head(true, num);
                my_itch_head.parse_input_file();
            } catch (std::exception& e) {
                std::cerr << "Error: " << e.what() << " \n";
                return 1;
            }
            return 0;
        }
        else {
            std::cerr << "Invalid command entered.. \n";
            return 1;
        }
    }
    else {
        std::cerr << "Invalid command entered.. \n";
        return 1;
    }
}
