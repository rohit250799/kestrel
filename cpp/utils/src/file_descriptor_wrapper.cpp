#include "kestrel/file_descriptor_wrapper.hpp"
#include <fcntl.h>
#include <sys/stat.h>
#include <system_error>
#include <stdexcept>
#include <cerrno>

namespace kestrel::io {

FileProperties::FileProperties(const char* input_file_path) {
    file_descriptor_ = open(input_file_path, O_RDONLY);
    if (file_descriptor_ == -1)
        throw std::system_error(errno, std::generic_category(), "Failed to open file");

    struct stat sb;
    if(fstat(file_descriptor_, &sb) == -1)
    //if (file_size_ == -1)
        throw std::system_error(errno, std::generic_category(), "Error in fstat");
    file_size_ = sb.st_size;
    if (file_size_ < 12)
        throw std::runtime_error("Binary file size cannot be < size of smallest message");
}

FileProperties::~FileProperties() {
    close(file_descriptor_);
}

} // kestrel::io
