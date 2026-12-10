#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#include "lib/bmp.hpp"

namespace test_utils {

inline std::filesystem::path TempPath(const std::string& name) {
    static std::mt19937_64 rng{std::random_device{}()};
    return std::filesystem::temp_directory_path() /
           ("bmp_test_" + std::to_string(rng()) + "_" + name);
}

struct TempFile {
    std::filesystem::path path;
    explicit TempFile(const std::string& name) : path(TempPath(name)) {}
    ~TempFile() {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
    std::string str() const { return path.string(); }
};

inline void PutU16(std::vector<uint8_t>& v, uint16_t x) {
    v.push_back(x & 0xFF);
    v.push_back((x >> 8) & 0xFF);
}
inline void PutU32(std::vector<uint8_t>& v, uint32_t x) {
    for (int i = 0; i < 4; ++i) v.push_back((x >> (8 * i)) & 0xFF);
}

struct Rgb {
    uint8_t r, g, b;
};

inline std::vector<uint8_t> MakeBmpBytes(int32_t w, int32_t h, const std::vector<std::vector<Rgb>>& px,
                                         bool top_down = false, uint16_t bit_count = 24,
                                         uint32_t compression = 0, uint32_t extra_gap = 0) {
    const uint32_t row_bytes = static_cast<uint32_t>(w) * 3;
    const uint32_t pad = (4 - row_bytes % 4) % 4;
    const uint32_t image_size = (row_bytes + pad) * static_cast<uint32_t>(h);
    const uint32_t off_bits = 54 + extra_gap;

    std::vector<uint8_t> v;
    v.push_back('B');
    v.push_back('M');
    PutU32(v, off_bits + image_size);
    PutU16(v, 0);
    PutU16(v, 0);
    PutU32(v, off_bits);
    PutU32(v, 40);
    PutU32(v, static_cast<uint32_t>(w));
    PutU32(v, static_cast<uint32_t>(top_down ? -h : h));
    PutU16(v, 1);
    PutU16(v, bit_count);
    PutU32(v, compression);
    PutU32(v, image_size);
    PutU32(v, 2835);
    PutU32(v, 2835);
    PutU32(v, 0);
    PutU32(v, 0);
    v.insert(v.end(), extra_gap, 0xEE);

    for (int32_t i = 0; i < h; ++i) {
        const int32_t y = top_down ? i : (h - 1 - i);
        for (int32_t x = 0; x < w; ++x) {
            const Rgb& p = px[y][x];
            v.push_back(p.b);
            v.push_back(p.g);
            v.push_back(p.r);
        }
        for (uint32_t k = 0; k < pad; ++k) v.push_back(0xAB);
    }
    return v;
}

inline void WriteFile(const std::filesystem::path& path, const std::vector<uint8_t>& bytes) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

inline std::vector<uint8_t> ReadFile(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

inline uint32_t ReadU32(const std::vector<uint8_t>& v, size_t off) {
    return v[off] | (v[off + 1] << 8) | (v[off + 2] << 16) | (static_cast<uint32_t>(v[off + 3]) << 24);
}
inline uint16_t ReadU16(const std::vector<uint8_t>& v, size_t off) {
    return static_cast<uint16_t>(v[off] | (v[off + 1] << 8));
}

inline std::vector<std::vector<Rgb>> Pattern(int w, int h) {
    std::vector<std::vector<Rgb>> px(h, std::vector<Rgb>(w));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            px[y][x] = {static_cast<uint8_t>(x * 37 + y * 11), static_cast<uint8_t>(x * 5 + y * 53),
                        static_cast<uint8_t>(200 - x * 3 - y * 7)};
    return px;
}

}
