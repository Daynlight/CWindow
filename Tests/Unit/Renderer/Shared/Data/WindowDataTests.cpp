// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cstring>
#include <new>
#include <type_traits>

#include "CWindow/Renderer/Shared/Data/WindowData.h"



namespace {

// default-initialized WindowData placed in memory filled with 0xFF,
// so members without an initializer show up as non-zero
struct DirtyWindowData {
  alignas(CW::Renderer::WindowData) unsigned char storage[sizeof(CW::Renderer::WindowData)];
  CW::Renderer::WindowData* data;

  DirtyWindowData() {
    std::memset(storage, 0xFF, sizeof(storage));
    data = new (storage) CW::Renderer::WindowData;
  };

  ~DirtyWindowData() {
    data->~WindowData();
  };
};

};



// =============================
// ======== WindowMode =========
// =============================
TEST(WindowModeEnum, KeepsExplicitValues) {
  EXPECT_EQ(static_cast<int>(CW::Renderer::WindowMode::WINDOW), 0);
  EXPECT_EQ(static_cast<int>(CW::Renderer::WindowMode::BORDERLESS), 1);
  EXPECT_EQ(static_cast<int>(CW::Renderer::WindowMode::FULLSCREEN), 3);
};



// =============================
// ========= Defaults ==========
// =============================
TEST(WindowDataDefaults, FlagsStartAsInAWindowedFocusedApp) {
  CW::Renderer::WindowData data;

  EXPECT_FALSE(data.should_close);
  EXPECT_FALSE(data.vsync);
  EXPECT_EQ(data.window_mode, CW::Renderer::WindowMode::WINDOW);
  EXPECT_TRUE(data.is_focused);
  EXPECT_FALSE(data.is_minimize);
  EXPECT_FALSE(data.is_maximize);
  EXPECT_TRUE(data.is_cursor_visible);
  EXPECT_TRUE(data.is_cursor_on);
};

TEST(WindowDataDefaults, TitleAndIcon) {
  CW::Renderer::WindowData data;

  EXPECT_EQ(data.title, "Window");
  EXPECT_TRUE(data.icon.empty());
};

TEST(WindowDataDefaults, DeltaTimeStartsAtZero) {
  CW::Renderer::WindowData data;

  EXPECT_EQ(data.delta_time, 0.0f);
};

TEST(WindowDataDefaults, SizeAndPositionStartZeroed) {
  DirtyWindowData dirty;

  EXPECT_EQ(dirty.data->width, 0u);
  EXPECT_EQ(dirty.data->height, 0u);
  EXPECT_EQ(dirty.data->x, 0u);
  EXPECT_EQ(dirty.data->y, 0u);
};



// =============================
// ============ Copy ===========
// =============================
TEST(WindowDataCopy, CopiesAllFields) {
  CW::Renderer::WindowData source;

  source.should_close = true;
  source.vsync = true;
  source.window_mode = CW::Renderer::WindowMode::FULLSCREEN;
  source.title = "Copy";
  source.is_focused = false;
  source.delta_time = 0.016f;
  source.width = 640;
  source.height = 480;
  source.x = 10;
  source.y = 20;
  source.icon = "icon.png";

  CW::Renderer::WindowData copy = source;

  EXPECT_TRUE(copy.should_close);
  EXPECT_TRUE(copy.vsync);
  EXPECT_EQ(copy.window_mode, CW::Renderer::WindowMode::FULLSCREEN);
  EXPECT_EQ(copy.title, "Copy");
  EXPECT_FALSE(copy.is_focused);
  EXPECT_EQ(copy.delta_time, 0.016f);
  EXPECT_EQ(copy.width, 640u);
  EXPECT_EQ(copy.height, 480u);
  EXPECT_EQ(copy.x, 10u);
  EXPECT_EQ(copy.y, 20u);
  EXPECT_EQ(copy.icon, "icon.png");
};

TEST(WindowDataCopy, CopiesAreIndependent) {
  CW::Renderer::WindowData source;
  CW::Renderer::WindowData copy = source;

  copy.title = "Changed";

  EXPECT_EQ(source.title, "Window");
};

TEST(WindowDataTraits, IsCopyableAndMovable) {
  EXPECT_TRUE(std::is_copy_constructible<CW::Renderer::WindowData>::value);
  EXPECT_TRUE(std::is_copy_assignable<CW::Renderer::WindowData>::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<CW::Renderer::WindowData>::value);
};
