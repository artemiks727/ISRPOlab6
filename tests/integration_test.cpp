#include <gtest/gtest.h>

#include <string>

#include "lib/bmp.hpp"
#include "lib/watermark.hpp"
#include "test_utils.hpp"

using namespace test_utils;

namespace {
const std::string kData = TEST_DATA_DIR;
constexpr double kAlpha = 0.3;
}

TEST(Integration, ResultMatchesExpected) {
    Bmp original, mark, expected;
    ASSERT_TRUE(original.load(kData + "/original.bmp"));
    ASSERT_TRUE(mark.load(kData + "/watermark.bmp"));
    ASSERT_TRUE(expected.load(kData + "/expected.bmp"));

    ASSERT_TRUE(ApplyWatermark(original, mark, kAlpha));

    TempFile out("result.bmp");
    ASSERT_TRUE(original.save(out.str()));

    Bmp result;
    ASSERT_TRUE(result.load(out.str()));
    ASSERT_EQ(result.width(), expected.width());
    ASSERT_EQ(result.height(), expected.height());
    for (uint32_t y = 0; y < result.height(); ++y)
        for (uint32_t x = 0; x < result.width(); ++x)
            for (int c = 0; c < 3; ++c)
                ASSERT_EQ(result.at(x, y)[c], expected.at(x, y)[c])
                    << "pixel (" << x << "," << y << ") channel " << c;
}

TEST(Integration, ResultFileIsByteIdenticalToExpected) {
    Bmp original, mark;
    ASSERT_TRUE(original.load(kData + "/original.bmp"));
    ASSERT_TRUE(mark.load(kData + "/watermark.bmp"));
    ASSERT_TRUE(ApplyWatermark(original, mark, kAlpha));
    TempFile out("result.bmp");
    ASSERT_TRUE(original.save(out.str()));
    EXPECT_EQ(ReadFile(out.path), ReadFile(kData + "/expected.bmp"));
}

TEST(Integration, OnlyWatermarkAreaChanged) {
    Bmp original, mark, before;
    ASSERT_TRUE(original.load(kData + "/original.bmp"));
    ASSERT_TRUE(before.load(kData + "/original.bmp"));
    ASSERT_TRUE(mark.load(kData + "/watermark.bmp"));
    ASSERT_TRUE(ApplyWatermark(original, mark, kAlpha));

    const uint32_t x0 = (original.width() - mark.width()) / 2;
    const uint32_t y0 = (original.height() - mark.height()) / 2;
    for (uint32_t y = 0; y < original.height(); ++y)
        for (uint32_t x = 0; x < original.width(); ++x) {
            const bool inside = x >= x0 && x < x0 + mark.width() && y >= y0 && y < y0 + mark.height();
            if (!inside) {
                EXPECT_EQ(original.at(x, y)[0], before.at(x, y)[0]) << "(" << x << "," << y << ")";
                EXPECT_EQ(original.at(x, y)[1], before.at(x, y)[1]);
                EXPECT_EQ(original.at(x, y)[2], before.at(x, y)[2]);
            }
        }
}
