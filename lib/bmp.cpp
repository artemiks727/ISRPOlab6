#include "bmp.hpp"
#include <fstream>
#include <iostream>

#pragma pack(push, 1)
struct FileHeader {
    uint16_t type;
    uint32_t size;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t off_bits;
};
struct InfoHeader {
    uint32_t size;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bit_count;
    uint32_t compression;
    uint32_t size_image;
    int32_t xppm;
    int32_t yppm;
    uint32_t colors;
    uint32_t colors_;
};
#pragma pack(pop)
static_assert(sizeof(FileHeader) == 14, "");
static_assert(sizeof(InfoHeader) == 40, "");
Bmp::Bmp(uint32_t width, uint32_t height, uint8_t r, uint8_t g, uint8_t b) {
    width_ = width;
    height_ = height;
    pixels_.resize(static_cast<size_t>(width) * height * 3);
    for (size_t i = 0; i < pixels_.size(); i += 3) {
        pixels_[i] = r;
        pixels_[i + 1] = g;
        pixels_[i + 2] = b;
    }
}
bool Bmp::load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::cerr << "Bmp::load: cannot open " << path << "\n";
        return false;
    }
    FileHeader fh{};
    in.read(reinterpret_cast<char*>(&fh), sizeof(fh));
    if (!in || fh.type != 0x4D42) {
        std::cerr << "Bmp::load: not a BMP file\n";
        return false;
    }
    InfoHeader ih{};
    in.read(reinterpret_cast<char*>(&ih), sizeof(ih));
    if (!in || ih.size < 40) {
        std::cerr << "Неверный заголовок bmp файла\n";
        return false;
    }
    if (ih.bit_count != 24 || ih.compression != 0) {
        std::cerr << "Поддерживаются только 24-битные bmp файлы без сжатия\n";
        return false;
    }
    bool topDown = ih.height < 0;
    uint32_t w = static_cast<uint32_t>(ih.width);
    uint32_t h = static_cast<uint32_t>(topDown ? -ih.height : ih.height);
    uint32_t rowBytes = w * 3;
    uint32_t padding = (4 - rowBytes % 4) % 4;
    uint32_t fileRowBytes = rowBytes + padding;
    width_ = w;
    height_ = h;
    pixels_.assign(static_cast<size_t>(w) * h * 3, 0);
    in.seekg(fh.off_bits, std::ios::beg);
    if (!in) {
        std::cerr << "Bmp::load: seek to pixel data failed\n";
        return false;
    }
    std::vector<uint8_t> row(fileRowBytes);
    for (uint32_t fileRow = 0; fileRow < h; ++fileRow) {
        in.read(reinterpret_cast<char*>(row.data()), fileRowBytes);
        if (!in) {
            std::cerr << "Bmp::load: truncated pixel data\n";
            return false;
        }
        const uint32_t y = topDown ? fileRow : (h - 1 - fileRow);
        for (uint32_t x = 0; x < w; ++x) {
            const uint8_t b = row[x * 3 + 0];
            const uint8_t g = row[x * 3 + 1];
            const uint8_t r = row[x * 3 + 2];
            uint8_t* p = &pixels_[(static_cast<size_t>(y) * w + x) * 3];
            p[0] = r;
            p[1] = g;
            p[2] = b;
        }
    }
    return true;
}
bool Bmp::save(const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    uint32_t rowBytes = width_ * 3;
    uint32_t padding = (4 - rowBytes % 4) % 4;
    uint32_t fileRowBytes = rowBytes + padding;
    uint32_t imageSize = fileRowBytes * height_;
    uint32_t fileSize = sizeof(FileHeader) + sizeof(InfoHeader) + imageSize;
    FileHeader fh{};
    fh.type = 0x4D42;
    fh.size = fileSize;
    fh.off_bits = sizeof(FileHeader) + sizeof(InfoHeader);
    InfoHeader ih{};
    ih.size = 40;
    ih.width = static_cast<int32_t>(width_);
    ih.height = static_cast<int32_t>(height_);
    ih.planes = 1;
    ih.bit_count = 24;
    ih.compression = 0;
    ih.size_image = imageSize;
    ih.xppm = 2835;
    ih.yppm = 2835;
    out.write(reinterpret_cast<const char*>(&fh), sizeof(fh));
    out.write(reinterpret_cast<const char*>(&ih), sizeof(ih));
    std::vector<uint8_t> row(fileRowBytes, 0);
    for (uint32_t fileRow = 0; fileRow < height_; ++fileRow) {
        const uint32_t y = height_ - 1 - fileRow;
        for (uint32_t x = 0; x < width_; ++x) {
            const uint8_t* p = &pixels_[(static_cast<size_t>(y) * width_ + x) * 3];
            row[x * 3 + 0] = p[2];
            row[x * 3 + 1] = p[1];
            row[x * 3 + 2] = p[0];
        }
        out.write(reinterpret_cast<const char*>(row.data()), fileRowBytes);
    }
    return static_cast<bool>(out);
}
uint8_t* Bmp::at(uint32_t x, uint32_t y)  {
    return &pixels_[(static_cast<size_t>(y) * width_ + x) * 3];
}