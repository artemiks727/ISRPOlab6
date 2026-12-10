#include "bmp.hpp"
#include <fstream>
#include <iostream>

#pragma pack(push, 1)
struct FileHeader {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
};
struct InfoHeader {
    uint32_t biSize;
    int32_t biWidth;
    int32_t biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t biXPelsPerMeter;
    int32_t biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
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
    if (!in || fh.bfType != 0x4D42) {
        std::cerr << "Bmp::load: not a BMP file\n";
        return false;
    }
    InfoHeader ih{};
    in.read(reinterpret_cast<char*>(&ih), sizeof(ih));
    if (!in || ih.biSize < 40) {
        std::cerr << "Bmp::load: invalid info header\n";
        return false;
    }
    if (ih.biBitCount != 24 || ih.biCompression != 0) {
        std::cerr << "Bmp::load: only 24-bit uncompressed BMP supported\n";
        return false;
    }
    if (ih.biWidth <= 0 || ih.biHeight == 0) {
        std::cerr << "Bmp::load: invalid dimensions\n";
        return false;
    }
    const bool topDown = ih.biHeight < 0;
    const uint32_t w = static_cast<uint32_t>(ih.biWidth);
    const uint32_t h = static_cast<uint32_t>(topDown ? -ih.biHeight : ih.biHeight);
    const uint32_t rowBytes = w * 3;
    const uint32_t padding = (4 - rowBytes % 4) % 4;
    const uint32_t fileRowBytes = rowBytes + padding;
    width_ = w;
    height_ = h;
    pixels_.assign(static_cast<size_t>(w) * h * 3, 0);
    in.seekg(fh.bfOffBits, std::ios::beg);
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
    if (empty()) {
        std::cerr << "Bmp::save: empty image\n";
        return false;
    }
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        std::cerr << "Bmp::save: cannot create " << path << "\n";
        return false;
    }
    const uint32_t rowBytes = width_ * 3;
    const uint32_t padding = (4 - rowBytes % 4) % 4;
    const uint32_t fileRowBytes = rowBytes + padding;
    const uint32_t imageSize = fileRowBytes * height_;
    const uint32_t fileSize =
        sizeof(FileHeader) + sizeof(InfoHeader) + imageSize;
    FileHeader fh{};
    fh.bfType = 0x4D42;
    fh.bfSize = fileSize;
    fh.bfOffBits = sizeof(FileHeader) + sizeof(InfoHeader);
    InfoHeader ih{};
    ih.biSize = 40;
    ih.biWidth = static_cast<int32_t>(width_);
    ih.biHeight = static_cast<int32_t>(height_);
    ih.biPlanes = 1;
    ih.biBitCount = 24;
    ih.biCompression = 0;
    ih.biSizeImage = imageSize;
    ih.biXPelsPerMeter = 2835;
    ih.biYPelsPerMeter = 2835;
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