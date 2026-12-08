// Host stand-in for util/fs.h: the parts overlay/src/font.cpp uses.
#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>
namespace fs = std::filesystem;
namespace fs_utils {
inline bool read_data(const fs::path &path, std::vector<uint8_t> &data) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    data.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !data.empty();
}
}
