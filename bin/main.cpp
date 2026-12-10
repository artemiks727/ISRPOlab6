#include <iostream>
#include <lib/bmp.hpp>

int main() {
    Bmp img(64, 64, 255, 0, 0);
    for (uint32_t i = 0; i < 64; ++i) {
        uint8_t* p = img.at(i, i);
        p[0] = 0;
        p[1] = 255;
        p[2] = 0;
    }
    if (!img.save("out.bmp")) {
        return 1;
    }
    Bmp loaded;
    if (!loaded.load("out.bmp")) {
        return 1;
    }
    std::cout << "Loaded " << loaded.width() << "x" << loaded.height() << "\n";
    for (size_t i = 0; i < loaded.pixels().size(); ++i) {
        loaded.pixels()[i] = 255 - loaded.pixels()[i];
    }
    if (!loaded.save("out_inverted.bmp")) {
        return 1;
    }
    return 0;
}