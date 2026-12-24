#ifndef KESTREL_UTILS_FILE_DESCRIPTOR_WRAPPER_H_
#define KESTREL_UTILS_FILE_DESCRIPTOR_WRAPPER_H_

#include <cstdint>
#include <unistd.h>
#include <utility>

namespace kestrel::io {

class FileProperties {
    public:
    FileProperties(const char* input_file_path="/media/coding/Quant_projects/kestrel/12302019.NASDAQ_ITCH50");
    ~FileProperties();

    FileProperties(const FileProperties& other) : file_descriptor_(other.file_descriptor_), file_size_(other.file_size_) {}
    FileProperties& operator=(const FileProperties& other) {
        FileProperties temp(other);
        std::swap(file_descriptor_, temp.file_descriptor_);
        std::swap(file_size_, temp.file_size_);
        return *this;
    }

    const int get_file_descriptor() const { return file_descriptor_; }
    const off_t get_file_size() const { return file_size_; }

    private:
    int file_descriptor_{-1};
    off_t file_size_{0};
};

} // kestrel::io

#endif
