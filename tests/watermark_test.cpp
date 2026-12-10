#include <gtest/gtest.h>

#include <cmath>

#include "lib/bmp.hpp"
#include "lib/watermark.hpp"
#include "test_utils.hpp"

namespace {

void ExpectPixel(Bmp& img, uint32_t x, uint32_t y, int r, int g, int b) {
    uint8_t* p = img.at(x, y);
    EXPECT_EQ(p[0], r) << "R at (" << x << "," << y << ")";
    EXPECT_EQ(p[1], g) << "G at (" << x << "," << y << ")";
    EXPECT_EQ(p[2], b) << "B at (" << x << "," << y << ")";
}

}

TEST(WatermarkBlend, GreenPlusRedHalf) {
    Bmp base(4, 4, 0, 255, 0);
    Bmp mark(4, 4, 255, 0, 0);
    ASSERT_TRUE(ApplyWatermark(base, mark, 0.5));
    for (uint32_t y = 0; y < 4; ++y)
        for (uint32_t x = 0; x < 4; ++x) ExpectPixel(base, x, y, 128, 128, 0);
}

TEST(WatermarkBlend, Alpha03) {
    Bmp base(2, 2, 100, 200, 50);
    Bmp mark(2, 2, 0, 0, 250);
    ASSERT_TRUE(ApplyWatermark(base, mark, 0.3));
    ExpectPixel(base, 0, 0, 70, 140, 110);
    ExpectPixel(base, 1, 1, 70, 140, 110);
}

TEST(WatermarkBlend, AlphaZeroKeepsOriginal) {
    Bmp base(3, 3, 12, 34, 56);
    Bmp mark(3, 3, 255, 255, 255);
    ASSERT_TRUE(ApplyWatermark(base, mark, 0.0));
    ExpectPixel(base, 1, 1, 12, 34, 56);
}

TEST(WatermarkBlend, AlphaOneGivesMark) {
    Bmp base(3, 3, 12, 34, 56);
    Bmp mark(3, 3, 7, 8, 9);
    ASSERT_TRUE(ApplyWatermark(base, mark, 1.0));
    ExpectPixel(base, 2, 2, 7, 8, 9);
}

TEST(WatermarkBlend, WhiteLightensBlackDarkens) {
    Bmp light(1, 1, 100, 100, 100), white(1, 1, 255, 255, 255);
    Bmp dark(1, 1, 100, 100, 100), black(1, 1, 0, 0, 0);
    ASSERT_TRUE(ApplyWatermark(light, white, 0.5));
    ASSERT_TRUE(ApplyWatermark(dark, black, 0.5));
    EXPECT_GT(light.at(0, 0)[0], 100);
    EXPECT_LT(dark.at(0, 0)[0], 100);
}

TEST(WatermarkBlend, SameImageUnchanged) {
    Bmp base(2, 2, 77, 88, 99), mark(2, 2, 77, 88, 99);
    ASSERT_TRUE(ApplyWatermark(base, mark, 0.4));
    ExpectPixel(base, 0, 1, 77, 88, 99);
}

TEST(WatermarkBlend, NoOverflowAtMax) {
    Bmp base(2, 2, 255, 255, 255), mark(2, 2, 255, 255, 255);
    for (double a : {0.3, 0.5, 0.7, 1.0}) {
        ASSERT_TRUE(ApplyWatermark(base, mark, a));
        ExpectPixel(base, 0, 0, 255, 255, 255);
    }
}

TEST(WatermarkBlend, MatchesFormulaForManyValues) {
    const double a = 0.3;
    for (int o = 0; o <= 255; o += 15)
        for (int m = 0; m <= 255; m += 17) {
            Bmp base(1, 1, o, o, o), mark(1, 1, m, m, m);
            ASSERT_TRUE(ApplyWatermark(base, mark, a));
            const int got = base.at(0, 0)[0];
            EXPECT_EQ(got, std::lround(o * (1 - a) + m * a)) << "o=" << o << " m=" << m;
            EXPECT_GE(got, std::min(o, m));
            EXPECT_LE(got, std::max(o, m));
        }
}

TEST(WatermarkPlacement, SizeOfBaseUnchanged) {
    Bmp base(10, 7), mark(3, 2, 255, 255, 255);
    ASSERT_TRUE(ApplyWatermark(base, mark, 0.5));
    EXPECT_EQ(base.width(), 10u);
    EXPECT_EQ(base.height(), 7u);
    EXPECT_EQ(base.pixels().size(), 10u * 7u * 3u);
}

TEST(WatermarkPlacement, SmallMarkOnlyCenterChanged) {
    Bmp base(10, 10, 0, 0, 0), mark(4, 4, 255, 255, 255);
    ASSERT_TRUE(ApplyWatermark(base, mark, 0.5));
    for (uint32_t y = 0; y < 10; ++y)
        for (uint32_t x = 0; x < 10; ++x) {
            const bool inside = x >= 3 && x <= 6 && y >= 3 && y <= 6;
            EXPECT_EQ(base.at(x, y)[0], inside ? 128 : 0) << "(" << x << "," << y << ")";
        }
}

TEST(WatermarkPlacement, MarkPixelsNotFlippedOrMirrored) {
    Bmp base(6, 5, 0, 0, 0);
    Bmp mark(2, 3);
    for (uint32_t y = 0; y < 3; ++y)
        for (uint32_t x = 0; x < 2; ++x) mark.at(x, y)[0] = static_cast<uint8_t>(10 * (y * 2 + x + 1));
    ASSERT_TRUE(ApplyWatermark(base, mark, 1.0));
    for (uint32_t y = 0; y < 3; ++y)
        for (uint32_t x = 0; x < 2; ++x) EXPECT_EQ(base.at(2 + x, 1 + y)[0], 10 * (y * 2 + x + 1));
}

TEST(WatermarkPlacement, LargerMarkIsCropped) {
    Bmp base(2, 2, 0, 0, 0);
    Bmp mark(4, 4);
    for (uint32_t y = 0; y < 4; ++y)
        for (uint32_t x = 0; x < 4; ++x) mark.at(x, y)[0] = static_cast<uint8_t>(y * 4 + x);
    ASSERT_TRUE(ApplyWatermark(base, mark, 1.0));
    EXPECT_EQ(base.at(0, 0)[0], 5);
    EXPECT_EQ(base.at(1, 0)[0], 6);
    EXPECT_EQ(base.at(0, 1)[0], 9);
    EXPECT_EQ(base.at(1, 1)[0], 10);
}

TEST(WatermarkPlacement, MarkNotModified) {
    Bmp base(4, 4, 1, 2, 3), mark(2, 2, 200, 100, 50);
    auto before = mark.pixels();
    ASSERT_TRUE(ApplyWatermark(base, mark, 0.5));
    EXPECT_EQ(mark.pixels(), before);
}

TEST(WatermarkErrors, EmptyImages) {
    Bmp empty, img(2, 2);
    EXPECT_FALSE(ApplyWatermark(empty, img, 0.5));
    EXPECT_FALSE(ApplyWatermark(img, empty, 0.5));
}

TEST(WatermarkErrors, AlphaOutOfRangeLeavesImageIntact) {
    Bmp base(2, 2, 10, 10, 10), mark(2, 2, 200, 200, 200);
    EXPECT_FALSE(ApplyWatermark(base, mark, -0.1));
    EXPECT_FALSE(ApplyWatermark(base, mark, 1.5));
    EXPECT_EQ(base.at(0, 0)[0], 10);
}
