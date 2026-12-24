// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <type_traits>

#define private public
#define protected public

#include "CWindow/Renderer/Shared/Texture/TextureData.h"  
#include "CWindow/Renderer/Shared/Texture/TextureLoader.h"

#undef private
#undef protected



namespace {

struct Image {
  int width;
  int height;
  int channels;
  std::vector<unsigned char> pixels;
};

Image makeImage(int width, int height, int channels) {
  Image image{width, height, channels, {}};
  image.pixels.resize(static_cast<size_t>(width) * height * channels);

  for(size_t i = 0; i < image.pixels.size(); i++)
    image.pixels[i] = static_cast<unsigned char>((i * 7 + 13) % 256);

  return image;
};

std::vector<unsigned char> buildTga(const Image& image) {
  std::vector<unsigned char> file(18, 0);

  file[2] = image.channels == 1 ? 3 : 2;
  file[12] = static_cast<unsigned char>(image.width & 0xFF);
  file[13] = static_cast<unsigned char>((image.width >> 8) & 0xFF);
  file[14] = static_cast<unsigned char>(image.height & 0xFF);
  file[15] = static_cast<unsigned char>((image.height >> 8) & 0xFF);
  file[16] = static_cast<unsigned char>(image.channels * 8);
  file[17] = image.channels == 4 ? 0x28 : 0x20;

  for(size_t i = 0; i < image.pixels.size(); i += image.channels) {
    const unsigned char* p = &image.pixels[i];

    if(image.channels == 1) {
      file.push_back(p[0]);
    }
    else {
      // TGA stores B, G, R(, A)
      file.push_back(p[2]);
      file.push_back(p[1]);
      file.push_back(p[0]);
      if(image.channels == 4) file.push_back(p[3]);
    };
  };

  return file;
};

// the loader flips images vertically, so the first loaded row is the last row of the file
std::vector<unsigned char> flippedRows(const Image& image) {
  const size_t row = static_cast<size_t>(image.width) * image.channels;
  std::vector<unsigned char> result(image.pixels.size());

  for(int y = 0; y < image.height; y++)
    std::copy_n(image.pixels.begin() + y * row, row, result.begin() + (image.height - 1 - y) * row);

  return result;
};

std::vector<unsigned char> pixelsOf(const CW::Renderer::TextureLoader& loader) {
  const size_t count = static_cast<size_t>(loader.data.width) * loader.data.height * loader.data.channels;
  return std::vector<unsigned char>(loader.data.data, loader.data.data + count);
};

struct TempFile {
  std::filesystem::path path;

  TempFile(const std::string& name, const std::vector<unsigned char>& bytes) {
    path = std::filesystem::temp_directory_path() / ("cw_texture_loader_" + name + ".tga");

    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  };

  ~TempFile() {
    std::error_code error;
    std::filesystem::remove(path, error);
  };
};

const std::string not_an_image = "this is not an image";

const unsigned char* asBytes(const std::string& text) {
  return reinterpret_cast<const unsigned char*>(text.data());
};

};



// =============================
// ======== TextureData ========
// =============================
TEST(TextureDataValueInitialization, IsZeroed) {
  CW::Renderer::TextureData data{};

  EXPECT_EQ(data.format, 0u);
  EXPECT_EQ(data.width, 0);
  EXPECT_EQ(data.height, 0);
  EXPECT_EQ(data.channels, 0);
  EXPECT_EQ(data.data, nullptr);
};

TEST(TextureDataDefaultInitialization, IsEmpty) {
  // requires default member initializers in the struct
  CW::Renderer::TextureData data;

  EXPECT_EQ(data.format, 0u);
  EXPECT_EQ(data.width, 0);
  EXPECT_EQ(data.height, 0);
  EXPECT_EQ(data.channels, 0);
  EXPECT_EQ(data.data, nullptr);
};

TEST(TextureDataTraits, IsTriviallyCopyable) {
  EXPECT_TRUE(std::is_trivially_copyable<CW::Renderer::TextureData>::value);
};

TEST(TextureDataCopy, SharesPixelPointer) {
  unsigned char pixels[4] = {1, 2, 3, 4};

  CW::Renderer::TextureData first{};
  first.width = 1;
  first.height = 1;
  first.channels = 4;
  first.format = GL_RGBA;
  first.data = pixels;

  CW::Renderer::TextureData second = first;

  // TextureData does not own its pixels
  EXPECT_EQ(second.data, first.data);
  EXPECT_EQ(second.width, 1);
  EXPECT_EQ(second.height, 1);
  EXPECT_EQ(second.channels, 4);
  EXPECT_EQ(second.format, first.format);
};



// =============================
// ===== Memory constructor ====
// =============================
TEST(TextureLoaderMemoryConstructor, LoadsRgbaImage) {
  const Image image = makeImage(3, 2, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(loader.data.width, 3);
  EXPECT_EQ(loader.data.height, 2);
  EXPECT_EQ(loader.data.channels, 4);
  EXPECT_EQ(loader.data.format, static_cast<GLenum>(GL_RGBA));
};

TEST(TextureLoaderMemoryConstructor, LoadsRgbImage) {
  const Image image = makeImage(3, 2, 3);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(loader.data.width, 3);
  EXPECT_EQ(loader.data.height, 2);
  EXPECT_EQ(loader.data.channels, 3);
  EXPECT_EQ(loader.data.format, static_cast<GLenum>(GL_RGB));
};

TEST(TextureLoaderMemoryConstructor, LoadsGrayImageAsRed) {
  const Image image = makeImage(3, 2, 1);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(loader.data.width, 3);
  EXPECT_EQ(loader.data.height, 2);
  EXPECT_EQ(loader.data.channels, 1);
  EXPECT_EQ(loader.data.format, static_cast<GLenum>(GL_RED));
};

TEST(TextureLoaderMemoryConstructor, KeepsWidthAndHeightSeparate) {
  const Image image = makeImage(5, 2, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(loader.data.width, 5);
  EXPECT_EQ(loader.data.height, 2);
};

TEST(TextureLoaderMemoryConstructor, LoadsSinglePixel) {
  const Image image = makeImage(1, 1, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(loader.data.width, 1);
  EXPECT_EQ(loader.data.height, 1);
  EXPECT_EQ(pixelsOf(loader), image.pixels);
};

TEST(TextureLoaderMemoryConstructor, PreservesRedGreenBlueOrder) {
  Image image{1, 1, 3, {255, 10, 20}};
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(loader.data.data[0], 255);
  EXPECT_EQ(loader.data.data[1], 10);
  EXPECT_EQ(loader.data.data[2], 20);
};

TEST(TextureLoaderMemoryConstructor, LoadsExactRgbaPixels) {
  const Image image = makeImage(3, 2, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(pixelsOf(loader), flippedRows(image));
};

TEST(TextureLoaderMemoryConstructor, LoadsExactRgbPixels) {
  const Image image = makeImage(3, 2, 3);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(pixelsOf(loader), flippedRows(image));
};

TEST(TextureLoaderMemoryConstructor, LoadsExactGrayPixels) {
  const Image image = makeImage(3, 2, 1);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(pixelsOf(loader), flippedRows(image));
};

TEST(TextureLoaderMemoryConstructor, FlipsImageVertically) {
  // top row red, bottom row blue
  Image image{1, 2, 3, {255, 0, 0,   0, 0, 255}};
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);

  // first row in memory is the bottom row of the file
  EXPECT_EQ(loader.data.data[0], 0);
  EXPECT_EQ(loader.data.data[1], 0);
  EXPECT_EQ(loader.data.data[2], 255);

  EXPECT_EQ(loader.data.data[3], 255);
  EXPECT_EQ(loader.data.data[4], 0);
  EXPECT_EQ(loader.data.data[5], 0);
};

TEST(TextureLoaderMemoryConstructor, InvalidBufferLeavesNoData) {
  CW::Renderer::TextureLoader loader(asBytes(not_an_image), not_an_image.size());

  EXPECT_EQ(loader.data.data, nullptr);
};

TEST(TextureLoaderMemoryConstructor, InvalidBufferKeepsMetadataZeroed) {
  // requires default member initializers in TextureData
  CW::Renderer::TextureLoader loader(asBytes(not_an_image), not_an_image.size());

  EXPECT_EQ(loader.data.format, 0u);
  EXPECT_EQ(loader.data.width, 0);
  EXPECT_EQ(loader.data.height, 0);
  EXPECT_EQ(loader.data.channels, 0);
};

TEST(TextureLoaderMemoryConstructor, EmptyBufferLeavesNoData) {
  const unsigned char dummy = 0;

  CW::Renderer::TextureLoader loader(&dummy, 0);

  EXPECT_EQ(loader.data.data, nullptr);
};

TEST(TextureLoaderMemoryConstructor, InvalidBufferCanBeDestroyed) {
  EXPECT_NO_THROW({
    CW::Renderer::TextureLoader loader(asBytes(not_an_image), not_an_image.size());
  });
};



// =============================
// ======= Path constructor ====
// =============================
TEST(TextureLoaderPathConstructor, LoadsImageFromFile) {
  const Image image = makeImage(3, 2, 4);
  TempFile file("loads_image", buildTga(image));

  CW::Renderer::TextureLoader loader(file.path.string());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(loader.data.width, 3);
  EXPECT_EQ(loader.data.height, 2);
  EXPECT_EQ(loader.data.channels, 4);
  EXPECT_EQ(loader.data.format, static_cast<GLenum>(GL_RGBA));
  EXPECT_EQ(pixelsOf(loader), flippedRows(image));
};

TEST(TextureLoaderPathConstructor, LoadsRgbFromFile) {
  const Image image = makeImage(4, 3, 3);
  TempFile file("loads_rgb", buildTga(image));

  CW::Renderer::TextureLoader loader(file.path.string());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(loader.data.channels, 3);
  EXPECT_EQ(loader.data.format, static_cast<GLenum>(GL_RGB));
  EXPECT_EQ(pixelsOf(loader), flippedRows(image));
};

TEST(TextureLoaderPathConstructor, LoadsGrayFromFile) {
  const Image image = makeImage(4, 3, 1);
  TempFile file("loads_gray", buildTga(image));

  CW::Renderer::TextureLoader loader(file.path.string());

  ASSERT_NE(loader.data.data, nullptr);
  EXPECT_EQ(loader.data.channels, 1);
  EXPECT_EQ(loader.data.format, static_cast<GLenum>(GL_RED));
  EXPECT_EQ(pixelsOf(loader), flippedRows(image));
};

TEST(TextureLoaderPathConstructor, MatchesMemoryConstructor) {
  const Image image = makeImage(3, 2, 4);
  const std::vector<unsigned char> bytes = buildTga(image);
  TempFile file("matches_memory", bytes);

  CW::Renderer::TextureLoader from_file(file.path.string());
  CW::Renderer::TextureLoader from_memory(bytes.data(), bytes.size());

  ASSERT_NE(from_file.data.data, nullptr);
  ASSERT_NE(from_memory.data.data, nullptr);

  EXPECT_EQ(from_file.data.width, from_memory.data.width);
  EXPECT_EQ(from_file.data.height, from_memory.data.height);
  EXPECT_EQ(from_file.data.channels, from_memory.data.channels);
  EXPECT_EQ(from_file.data.format, from_memory.data.format);
  EXPECT_EQ(pixelsOf(from_file), pixelsOf(from_memory));
};

TEST(TextureLoaderPathConstructor, OwnsSeparateBuffers) {
  const Image image = makeImage(2, 2, 4);
  const std::vector<unsigned char> bytes = buildTga(image);

  CW::Renderer::TextureLoader first(bytes.data(), bytes.size());
  CW::Renderer::TextureLoader second(bytes.data(), bytes.size());

  ASSERT_NE(first.data.data, nullptr);
  ASSERT_NE(second.data.data, nullptr);
  EXPECT_NE(first.data.data, second.data.data);
};

TEST(TextureLoaderPathConstructor, MissingFileLeavesNoData) {
  const std::filesystem::path missing = std::filesystem::temp_directory_path() / "cw_texture_loader_does_not_exist.tga";

  CW::Renderer::TextureLoader loader(missing.string());

  EXPECT_EQ(loader.data.data, nullptr);
};

TEST(TextureLoaderPathConstructor, EmptyPathLeavesNoData) {
  CW::Renderer::TextureLoader loader{std::string("")};

  EXPECT_EQ(loader.data.data, nullptr);
};

TEST(TextureLoaderPathConstructor, NotAnImageFileLeavesNoData) {
  TempFile file("not_an_image", std::vector<unsigned char>(not_an_image.begin(), not_an_image.end()));

  CW::Renderer::TextureLoader loader(file.path.string());

  EXPECT_EQ(loader.data.data, nullptr);
};



// =============================
// ========== Traits ===========
// =============================
TEST(TextureLoaderTraits, IsMoveOnly) {
  EXPECT_FALSE(std::is_copy_constructible<CW::Renderer::TextureLoader>::value);
  EXPECT_FALSE(std::is_copy_assignable<CW::Renderer::TextureLoader>::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<CW::Renderer::TextureLoader>::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<CW::Renderer::TextureLoader>::value);
};



// =============================
// ========== Move =============
// =============================
TEST(TextureLoaderMoveConstructor, TransfersPixels) {
  const Image image = makeImage(3, 2, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader source(file.data(), file.size());

  ASSERT_NE(source.data.data, nullptr);
  const unsigned char* pixels = source.data.data;

  CW::Renderer::TextureLoader moved(std::move(source));

  EXPECT_EQ(moved.data.data, pixels);
  EXPECT_EQ(moved.data.width, 3);
  EXPECT_EQ(moved.data.height, 2);
  EXPECT_EQ(moved.data.channels, 4);
  EXPECT_EQ(moved.data.format, static_cast<GLenum>(GL_RGBA));
  EXPECT_EQ(pixelsOf(moved), flippedRows(image));

  EXPECT_EQ(source.data.data, nullptr);
};

TEST(TextureLoaderMoveConstructor, FromFailedLoadStaysEmpty) {
  CW::Renderer::TextureLoader source(asBytes(not_an_image), not_an_image.size());

  CW::Renderer::TextureLoader moved(std::move(source));

  EXPECT_EQ(moved.data.data, nullptr);
  EXPECT_EQ(source.data.data, nullptr);
};

TEST(TextureLoaderMoveConstructor, DestroyingMovedFromKeepsPixels) {
  const Image image = makeImage(3, 2, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader moved(asBytes(not_an_image), not_an_image.size());

  {
    CW::Renderer::TextureLoader source(file.data(), file.size());
    moved = std::move(source);
  };

  // reading freed memory would be flagged by ASAN or valgrind
  ASSERT_NE(moved.data.data, nullptr);
  EXPECT_EQ(pixelsOf(moved), flippedRows(image));
};

TEST(TextureLoaderMoveAssignment, TransfersPixels) {
  const Image first_image = makeImage(3, 2, 4);
  const Image second_image = makeImage(2, 2, 3);
  const std::vector<unsigned char> first_file = buildTga(first_image);
  const std::vector<unsigned char> second_file = buildTga(second_image);

  CW::Renderer::TextureLoader source(first_file.data(), first_file.size());
  CW::Renderer::TextureLoader target(second_file.data(), second_file.size());

  ASSERT_NE(source.data.data, nullptr);
  ASSERT_NE(target.data.data, nullptr);
  const unsigned char* source_pixels = source.data.data;

  target = std::move(source);

  EXPECT_EQ(target.data.data, source_pixels);
  EXPECT_EQ(target.data.width, 3);
  EXPECT_EQ(target.data.height, 2);
  EXPECT_EQ(target.data.channels, 4);
  EXPECT_EQ(target.data.format, static_cast<GLenum>(GL_RGBA));
  EXPECT_EQ(pixelsOf(target), flippedRows(first_image));

  EXPECT_EQ(source.data.data, nullptr);
};

TEST(TextureLoaderMoveAssignment, ReplacesFailedLoad) {
  const Image image = makeImage(2, 2, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader source(file.data(), file.size());
  CW::Renderer::TextureLoader target(asBytes(not_an_image), not_an_image.size());

  target = std::move(source);

  ASSERT_NE(target.data.data, nullptr);
  EXPECT_EQ(pixelsOf(target), flippedRows(image));
};

TEST(TextureLoaderMoveAssignment, FromFailedLoadClearsTarget) {
  const Image image = makeImage(2, 2, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader source(asBytes(not_an_image), not_an_image.size());
  CW::Renderer::TextureLoader target(file.data(), file.size());

  ASSERT_NE(target.data.data, nullptr);

  target = std::move(source);

  EXPECT_EQ(target.data.data, nullptr);
};

TEST(TextureLoaderMoveAssignment, SelfAssignmentKeepsPixels) {
  const Image image = makeImage(3, 2, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader loader(file.data(), file.size());

  ASSERT_NE(loader.data.data, nullptr);
  const unsigned char* pixels = loader.data.data;

  CW::Renderer::TextureLoader& alias = loader;
  loader = std::move(alias);

  EXPECT_EQ(loader.data.data, pixels);
  EXPECT_EQ(pixelsOf(loader), flippedRows(image));
};

TEST(TextureLoaderMoveAssignment, ChainOfMovesKeepsPixelsAlive) {
  const Image image = makeImage(3, 2, 4);
  const std::vector<unsigned char> file = buildTga(image);

  CW::Renderer::TextureLoader first(file.data(), file.size());
  CW::Renderer::TextureLoader second(std::move(first));
  CW::Renderer::TextureLoader third(std::move(second));

  ASSERT_NE(third.data.data, nullptr);
  EXPECT_EQ(first.data.data, nullptr);
  EXPECT_EQ(second.data.data, nullptr);
  EXPECT_EQ(pixelsOf(third), flippedRows(image));
};
