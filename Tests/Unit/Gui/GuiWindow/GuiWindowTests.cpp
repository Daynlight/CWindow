// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cstdlib>
#include <functional>
#include <type_traits>

#include <unistd.h>

#define private public
#define protected public

#include "CWindow/Gui/Shared/GuiWindow/GuiWindow.h"

#undef private
#undef protected



extern CW::Renderer::Renderer renderer;



// =============================
// ======= Constructors ========
// =============================
TEST(GuiWindowDefaultConstructor, CallbacksStartEmpty) {
  CW::Gui::GuiWindow window;

  EXPECT_FALSE(static_cast<bool>(window.onRender));
  EXPECT_FALSE(static_cast<bool>(window.onDestroy));
};

TEST(GuiWindowConstructor, StoresRenderCallback) {
  int renders = 0;
  CW::Gui::GuiWindow window([&](CW::Renderer::iRenderer*) { renders++; });

  ASSERT_TRUE(static_cast<bool>(window.onRender));

  window.onRender(&renderer);
  window.onRender(&renderer);

  EXPECT_EQ(renders, 2);
};

TEST(GuiWindowConstructor, RenderCallbackReceivesRenderer) {
  CW::Renderer::iRenderer* seen = nullptr;
  CW::Gui::GuiWindow window([&](CW::Renderer::iRenderer* r) { seen = r; });

  window.onRender(&renderer);

  EXPECT_EQ(seen, static_cast<CW::Renderer::iRenderer*>(&renderer));
};

TEST(GuiWindowConstructor, DefaultDestroyCallbackIsANoOp) {
  CW::Gui::GuiWindow window([](CW::Renderer::iRenderer*) {});

  ASSERT_TRUE(static_cast<bool>(window.onDestroy));
  EXPECT_NO_THROW(window.onDestroy());
};

TEST(GuiWindowConstructor, StoresDestroyCallback) {
  int destroys = 0;
  CW::Gui::GuiWindow window([](CW::Renderer::iRenderer*) {}, [&]() { destroys++; });

  window.onDestroy();

  EXPECT_EQ(destroys, 1);
};



// =============================
// ======== Destructor =========
// =============================
TEST(GuiWindowDestructor, RunsDestroyCallbackOnce) {
  int destroys = 0;

  {
    CW::Gui::GuiWindow window([](CW::Renderer::iRenderer*) {}, [&]() { destroys++; });

    EXPECT_EQ(destroys, 0);
  };

  EXPECT_EQ(destroys, 1);
};

TEST(GuiWindowDestructor, DefaultConstructedWindowCanBeDestroyed) {
  // runs in a child process, an uncaught exception in the destructor would otherwise kill the whole test binary
  EXPECT_EXIT({
    { CW::Gui::GuiWindow window; }
    ::_exit(0);
  }, ::testing::ExitedWithCode(0), "");
};



// =============================
// ============ Copy ===========
// =============================
TEST(GuiWindowCopy, CopiesCallbacks) {
  int renders = 0;
  int destroys = 0;

  CW::Gui::GuiWindow source([&](CW::Renderer::iRenderer*) { renders++; }, [&]() { destroys++; });
  CW::Gui::GuiWindow copy(source);

  copy.onRender(&renderer);
  copy.onDestroy();

  EXPECT_EQ(renders, 1);
  EXPECT_EQ(destroys, 1);
};

TEST(GuiWindowCopy, EveryCopyRunsDestroyCallback) {
  int destroys = 0;

  {
    CW::Gui::GuiWindow source([](CW::Renderer::iRenderer*) {}, [&]() { destroys++; });
    CW::Gui::GuiWindow copy(source);
  };

  // documents the current behavior: onDestroy runs once per object, not once per logical window
  EXPECT_EQ(destroys, 2);
};

TEST(GuiWindowCopy, AssignmentReplacesCallbacks) {
  int first_renders = 0;
  int second_renders = 0;

  CW::Gui::GuiWindow first([&](CW::Renderer::iRenderer*) { first_renders++; });
  CW::Gui::GuiWindow second([&](CW::Renderer::iRenderer*) { second_renders++; });

  first = second;
  first.onRender(&renderer);

  EXPECT_EQ(first_renders, 0);
  EXPECT_EQ(second_renders, 1);
};
