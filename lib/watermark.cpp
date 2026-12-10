#include "watermark.hpp"

#include <algorithm>
#include <cmath>

bool ApplyWatermark(Bmp& base, Bmp& watermark, double alpha) {
    if (base.empty() || watermark.empty()) {
        return false;
    }

    if (alpha < 0.0 || alpha > 1.0) {
        return false;
    }

    const uint32_t base_width = base.width();
    const uint32_t base_height = base.height();

    const uint32_t mark_width = watermark.width();
    const uint32_t mark_height = watermark.height();

    const uint32_t overlay_width = std::min(base_width, mark_width);
    const uint32_t overlay_height = std::min(base_height, mark_height);

    const uint32_t base_x = (base_width - overlay_width) / 2;
    const uint32_t base_y = (base_height - overlay_height) / 2;

    const uint32_t mark_x = (mark_width - overlay_width) / 2;
    const uint32_t mark_y = (mark_height - overlay_height) / 2;

    const double original_weight = 1.0 - alpha;

    for (uint32_t y = 0; y < overlay_height; ++y) {
        for (uint32_t x = 0; x < overlay_width; ++x) {
            uint8_t* original_pixel = base.at(base_x + x, base_y + y);
            uint8_t* mark_pixel = watermark.at(mark_x + x, mark_y + y);

            for (int channel = 0; channel < 3; ++channel) {
                const double blended =
                    original_pixel[channel] * original_weight +
                    mark_pixel[channel] * alpha;

                original_pixel[channel] =
                    static_cast<uint8_t>(std::lround(blended));
            }
        }
    }

    return true;
}
