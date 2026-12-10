#include <gtest/gtest.h>

#include "lib/bmp.hpp"
#include "test_utils.hpp"

using namespace test_utils;

TEST(BmpConstruct, DefaultIsEmpty) {
    Bmp img;
    EXPECT_TRUE(img.empty());
    EXPECT_EQ(img.width(), 0u);
    EXPECT_EQ(img.height(), 0u);
}

TEST(BmpConstruct, FillsWithColor) {
    Bmp img(4, 3, 10, 20, 30);
    ASSERT_FALSE(img.empty());
    EXPECT_EQ(img.width(), 4u);
    EXPECT_EQ(img.height(), 3u);
    EXPECT_EQ(img.pixels().size(), 4u * 3u * 3u);
    for (uint32_t y = 0; y < 3; ++y)
        for (uint32_t x = 0; x < 4; ++x) {
            uint8_t* p = img.at(x, y);
            EXPECT_EQ(p[0], 10);
            EXPECT_EQ(p[1], 20);
            EXPECT_EQ(p[2], 30);
        }
}

TEST(BmpConstruct, ZeroSizeIsEmpty) {
    EXPECT_TRUE(Bmp(0, 5).empty());
    EXPECT_TRUE(Bmp(5, 0).empty());
}

TEST(BmpConstruct, AtAddressesCorrectPixel) {
    Bmp img(3, 2);
    img.at(2, 1)[0] = 99;
    EXPECT_EQ(img.pixels()[15], 99);
    EXPECT_EQ(img.at(0, 0)[0], 0);
}

class BmpLoadWidth : public ::testing::TestWithParam<int> {};

TEST_P(BmpLoadWidth, ReadsPixelsAndSkipsPadding) {
    const int w = GetParam(), h = 3;
    auto px = Pattern(w, h);
    TempFile f("load.bmp");
    WriteFile(f.path, MakeBmpBytes(w, h, px));

    Bmp img;
    ASSERT_TRUE(img.load(f.str()));
    ASSERT_EQ(img.width(), static_cast<uint32_t>(w));
    ASSERT_EQ(img.height(), static_cast<uint32_t>(h));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            uint8_t* p = img.at(x, y);
            EXPECT_EQ(p[0], px[y][x].r) << "x=" << x << " y=" << y;
            EXPECT_EQ(p[1], px[y][x].g) << "x=" << x << " y=" << y;
            EXPECT_EQ(p[2], px[y][x].b) << "x=" << x << " y=" << y;
        }
}

INSTANTIATE_TEST_SUITE_P(AllPaddings, BmpLoadWidth, ::testing::Values(1, 2, 3, 4, 5, 7));

TEST(BmpLoad, BottomUpIsNotFlipped) {
    std::vector<std::vector<Rgb>> px = {{{255, 0, 0}, {255, 0, 0}}, {{0, 0, 255}, {0, 0, 255}}};
    TempFile f("bu.bmp");
    WriteFile(f.path, MakeBmpBytes(2, 2, px));
    Bmp img;
    ASSERT_TRUE(img.load(f.str()));
    EXPECT_EQ(img.at(0, 0)[0], 255);
    EXPECT_EQ(img.at(0, 0)[2], 0);
    EXPECT_EQ(img.at(0, 1)[0], 0);
    EXPECT_EQ(img.at(0, 1)[2], 255);
}

TEST(BmpLoad, ChannelOrderBgrToRgb) {
    std::vector<std::vector<Rgb>> px = {{{1, 2, 3}}};
    TempFile f("bgr.bmp");
    WriteFile(f.path, MakeBmpBytes(1, 1, px));
    Bmp img;
    ASSERT_TRUE(img.load(f.str()));
    EXPECT_EQ(img.at(0, 0)[0], 1);
    EXPECT_EQ(img.at(0, 0)[1], 2);
    EXPECT_EQ(img.at(0, 0)[2], 3);
}

TEST(BmpLoad, TopDownNegativeHeight) {
    auto px = Pattern(3, 4);
    TempFile f("td.bmp");
    WriteFile(f.path, MakeBmpBytes(3, 4, px, true));
    Bmp img;
    ASSERT_TRUE(img.load(f.str()));
    EXPECT_EQ(img.height(), 4u);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 3; ++x) EXPECT_EQ(img.at(x, y)[1], px[y][x].g);
}

TEST(BmpLoad, RespectsPixelOffset) {
    auto px = Pattern(2, 2);
    TempFile f("off.bmp");
    WriteFile(f.path, MakeBmpBytes(2, 2, px, false, 24, 0, 16));
    Bmp img;
    ASSERT_TRUE(img.load(f.str()));
    EXPECT_EQ(img.at(1, 1)[0], px[1][1].r);
}

TEST(BmpLoadErrors, MissingFile) {
    Bmp img;
    EXPECT_FALSE(img.load("/definitely/not/existing/file.bmp"));
}

TEST(BmpLoadErrors, WrongSignature) {
    auto bytes = MakeBmpBytes(2, 2, Pattern(2, 2));
    bytes[0] = 'X';
    TempFile f("sig.bmp");
    WriteFile(f.path, bytes);
    Bmp img;
    EXPECT_FALSE(img.load(f.str()));
}

TEST(BmpLoadErrors, EmptyFile) {
    TempFile f("empty.bmp");
    WriteFile(f.path, {});
    Bmp img;
    EXPECT_FALSE(img.load(f.str()));
}

TEST(BmpLoadErrors, Not24Bit) {
    TempFile f("32.bmp");
    WriteFile(f.path, MakeBmpBytes(2, 2, Pattern(2, 2), false, 32));
    Bmp img;
    EXPECT_FALSE(img.load(f.str()));
}

TEST(BmpLoadErrors, Compressed) {
    TempFile f("rle.bmp");
    WriteFile(f.path, MakeBmpBytes(2, 2, Pattern(2, 2), false, 24, 1));
    Bmp img;
    EXPECT_FALSE(img.load(f.str()));
}

TEST(BmpLoadErrors, TruncatedHeader) {
    auto bytes = MakeBmpBytes(2, 2, Pattern(2, 2));
    bytes.resize(30);
    TempFile f("trh.bmp");
    WriteFile(f.path, bytes);
    Bmp img;
    EXPECT_FALSE(img.load(f.str()));
}

TEST(BmpLoadErrors, TruncatedPixels) {
    auto bytes = MakeBmpBytes(4, 4, Pattern(4, 4));
    bytes.resize(bytes.size() - 5);
    TempFile f("trp.bmp");
    WriteFile(f.path, bytes);
    Bmp img;
    EXPECT_FALSE(img.load(f.str()));
}

class BmpSaveWidth : public ::testing::TestWithParam<int> {};

TEST_P(BmpSaveWidth, HeaderFieldsAndFileSize) {
    const uint32_t w = GetParam(), h = 3;
    const uint32_t stride = (w * 3 + 3) / 4 * 4;
    Bmp img(w, h, 1, 2, 3);
    TempFile f("save.bmp");
    ASSERT_TRUE(img.save(f.str()));

    auto b = ReadFile(f.path);
    ASSERT_EQ(b.size(), 54u + stride * h);
    EXPECT_EQ(b[0], 'B');
    EXPECT_EQ(b[1], 'M');
    EXPECT_EQ(ReadU32(b, 2), b.size());
    EXPECT_EQ(ReadU32(b, 10), 54u);
    EXPECT_EQ(ReadU32(b, 14), 40u);
    EXPECT_EQ(ReadU32(b, 18), w);
    EXPECT_EQ(ReadU32(b, 22), h);
    EXPECT_EQ(ReadU16(b, 26), 1u);
    EXPECT_EQ(ReadU16(b, 28), 24u);
    EXPECT_EQ(ReadU32(b, 30), 0u);
    EXPECT_EQ(ReadU32(b, 34), stride * h);
    EXPECT_EQ(b[54], 3);
    EXPECT_EQ(b[55], 2);
    EXPECT_EQ(b[56], 1);
    for (uint32_t k = w * 3; k < stride; ++k) EXPECT_EQ(b[54 + k], 0) << "padding byte " << k;
}

INSTANTIATE_TEST_SUITE_P(AllPaddings, BmpSaveWidth, ::testing::Values(1, 2, 3, 4, 5));

TEST(BmpSave, WritesBottomRowFirst) {
    Bmp img(1, 2);
    img.at(0, 0)[0] = 200;
    img.at(0, 1)[0] = 50;
    TempFile f("order.bmp");
    ASSERT_TRUE(img.save(f.str()));
    auto b = ReadFile(f.path);
    EXPECT_EQ(b[54 + 2], 50);
    EXPECT_EQ(b[54 + 4 + 2], 200);
}

TEST(BmpSave, InvalidPathFails) {
    Bmp img(2, 2);
    EXPECT_FALSE(img.save("/definitely/not/existing/dir/out.bmp"));
}

TEST(BmpRoundTrip, PixelsPreserved) {
    for (int w : {1, 2, 3, 4, 5, 13}) {
        for (int h : {1, 2, 7}) {
            Bmp img(w, h);
            auto px = Pattern(w, h);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x) {
                    img.at(x, y)[0] = px[y][x].r;
                    img.at(x, y)[1] = px[y][x].g;
                    img.at(x, y)[2] = px[y][x].b;
                }
            TempFile f("rt.bmp");
            ASSERT_TRUE(img.save(f.str()));
            Bmp loaded;
            ASSERT_TRUE(loaded.load(f.str())) << w << "x" << h;
            EXPECT_EQ(loaded.width(), img.width());
            EXPECT_EQ(loaded.height(), img.height());
            EXPECT_EQ(loaded.pixels(), img.pixels()) << w << "x" << h;
        }
    }
}

TEST(BmpRoundTrip, LoadSaveIsByteIdentical) {
    auto bytes = MakeBmpBytes(5, 3, Pattern(5, 3));
    for (size_t i = 54; i < bytes.size(); ++i)
        if ((i - 54) % 16 >= 15) bytes[i] = 0;
    TempFile in("in.bmp"), out("out.bmp");
    WriteFile(in.path, bytes);
    Bmp img;
    ASSERT_TRUE(img.load(in.str()));
    ASSERT_TRUE(img.save(out.str()));
    EXPECT_EQ(ReadFile(out.path), bytes);
}
