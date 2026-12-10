#pragma once
#include <cstdint>
#include <string>
#include <vector>

class Bmp {
   public:
    Bmp() = default;
    Bmp(uint32_t width, uint32_t height, uint8_t r = 0, uint8_t g = 0, uint8_t b = 0);
    bool load(const std::string& path);
    bool save(const std::string& path);
    uint32_t width() { return width_; }
    uint32_t height() { return height_; }
    bool empty() { return width_ == 0 || height_ == 0; }
    uint8_t* at(uint32_t x, uint32_t y);
    std::vector<uint8_t>& pixels() { return pixels_; }

   private:
    uint32_t width_ = 0;
    uint32_t height_ = 0;
    std::vector<uint8_t> pixels_;
};