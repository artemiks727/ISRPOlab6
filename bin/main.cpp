#include <iostream>
#include <string>

#include "../lib/bmp.hpp"
#include "../lib/watermark.hpp"

int main() {
    Bmp original;
    Bmp mark;

    std::string original_name = "ovoshi.bmp";
    if (!original.load(original_name)) {
        std::cerr << "Cannot load original image\n";
        return 1;
    }

    std::string watermark_name = "out.bmp";
    if (!mark.load(watermark_name)) {
        std::cerr << "Cannot load watermark image\n";
        return 1;
    }

    if (!ApplyWatermark(original, mark, 0.3)) {
        std::cerr << "Cannot apply watermark\n";
        return 1;
    }

    std::string result_name = "result.bmp";
    if (!original.save(result_name)) {
        std::cerr << "Cannot save result\n";
        return 1;
    }

    std::cout << "Watermark applied successfully!\n";

    return 0;
}