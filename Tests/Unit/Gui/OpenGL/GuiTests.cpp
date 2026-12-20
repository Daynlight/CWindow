// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <algorithm>
#include <functional>
#include <string>
#include <type_traits>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"

#define private public
#define protected public

#include "CWindow/Gui/OpenGL/Gui.h"

#undef private
#undef protected



// the GL context comes from the shared global `renderer` defined in RendererContext.cpp
extern CW::Renderer::Renderer renderer;

namespace {

// keeps ImGui from writing window.ini while tests render frames
const auto quiet = [](ImGuiIO& io) { io.IniFilename = nullptr; };

struct Counters {
  int renders = 0;
  int destroys = 0;
  CW::Renderer::iRenderer* seen = nullptr;
};

CW::Gui::GuiWindow makeWindow(Counters& counters) {
  return CW::Gui::GuiWindow(
    [&counters](CW::Renderer::iRenderer* r) { counters.renders++; counters.seen = r; },
    [&counters]() { counters.destroys++; });
};

};



// =============================
// ========== Traits ===========
// =============================
TEST(GuiTraits, ImplementsInterface) {
  EXPECT_TRUE((std::is_base_of<CW::Gui::iGui, CW::Gui::Gui>::value));
  EXPECT_TRUE(std::is_abstract<CW::Gui::iGui>::value);
};

TEST(GuiTraits, InterfaceHasVirtualDestructor) {
  EXPECT_TRUE(std::has_virtual_destructor<CW::Gui::iGui>::value);
};

TEST(GuiTraits, IsNotCopyable) {
  EXPECT_FALSE(std::is_copy_constructible<CW::Gui::Gui>::value);
  EXPECT_FALSE(std::is_copy_assignable<CW::Gui::Gui>::value);
};



// =============================
// ======= Constructors ========
// =============================
TEST(GuiConstructor, CreatesImGuiContext) {
  CW::Gui::Gui gui(&renderer, quiet);

  EXPECT_NE(ImGui::GetCurrentContext(), nullptr);
};

TEST(GuiConstructor, EnablesDockingAndNavigation) {
  CW::Gui::Gui gui(&renderer, quiet);

  const ImGuiIO& io = ImGui::GetIO();

  EXPECT_TRUE(io.ConfigFlags & ImGuiConfigFlags_DockingEnable);
  EXPECT_TRUE(io.ConfigFlags & ImGuiConfigFlags_NavEnableKeyboard);
  EXPECT_TRUE(io.ConfigFlags & ImGuiConfigFlags_NavEnableGamepad);
};

TEST(GuiConstructor, StoresRenderer) {
  CW::Gui::Gui gui(&renderer, quiet);

  EXPECT_EQ(gui.renderer, static_cast<CW::Renderer::iRenderer*>(&renderer));
};

TEST(GuiConstructor, InstallsDefaultWorkspace) {
  CW::Gui::Gui gui(&renderer, quiet);

  EXPECT_TRUE(static_cast<bool>(gui.workspace));
};

TEST(GuiConstructor, StartsWithoutWindows) {
  CW::Gui::Gui gui(&renderer, quiet);

  EXPECT_TRUE(gui.windows.empty());
};

TEST(GuiConstructor, RunsStyleCallbackWithTheContextIO) {
  ImGuiIO* received = nullptr;

  CW::Gui::Gui gui(&renderer, [&](ImGuiIO& io) { received = &io; });

  EXPECT_EQ(received, &ImGui::GetIO());
};

TEST(GuiConstructor, DefaultStyleKeepsIniFilename) {
  CW::Gui::Gui gui(&renderer);

  ASSERT_NE(ImGui::GetIO().IniFilename, nullptr);
  EXPECT_STREQ(ImGui::GetIO().IniFilename, "window.ini");
};

TEST(GuiConstructor, StyleCallbackRunsAfterDefaults) {
  CW::Gui::Gui gui(&renderer, quiet);

  EXPECT_EQ(ImGui::GetIO().IniFilename, nullptr);
};



// =============================
// ======== Destructor =========
// =============================
TEST(GuiDestructor, DestroysImGuiContext) {
  {
    CW::Gui::Gui gui(&renderer, quiet);

    ASSERT_NE(ImGui::GetCurrentContext(), nullptr);
  };

  EXPECT_EQ(ImGui::GetCurrentContext(), nullptr);
};

TEST(GuiDestructor, CanBeRecreatedAfterDestruction) {
  { CW::Gui::Gui first(&renderer, quiet); };

  EXPECT_NO_THROW({ CW::Gui::Gui second(&renderer, quiet); });
};

TEST(GuiDestructor, RunsDestroyCallbacksOfStoredWindows) {
  Counters counters;
  CW::Gui::GuiWindow window = makeWindow(counters);

  {
    CW::Gui::Gui gui(&renderer, quiet);
    gui.addWindow("window", window);

    ASSERT_EQ(counters.destroys, 0);
  };

  // only the stored copy is gone, the local window is still alive
  EXPECT_EQ(counters.destroys, 1);
};



// =============================
// ===== Window management =====
// =============================
TEST(GuiAddWindow, StoresWindowUnderName) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);

  gui.addWindow("first", makeWindow(counters));

  EXPECT_EQ(gui.windows.size(), 1u);
  EXPECT_EQ(gui.windows.count("first"), 1u);
};

TEST(GuiAddWindow, StoresSeveralWindows) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);

  gui.addWindow("first", makeWindow(counters));
  gui.addWindow("second", makeWindow(counters));

  EXPECT_EQ(gui.windows.size(), 2u);
};

TEST(GuiAddWindow, SameNameReplacesWindow) {
  Counters first;
  Counters second;
  CW::Gui::Gui gui(&renderer, quiet);

  gui.addWindow("window", makeWindow(first));
  gui.addWindow("window", makeWindow(second));

  ASSERT_EQ(gui.windows.size(), 1u);

  gui.windows.at("window").onRender(&renderer);

  EXPECT_EQ(first.renders, 0);
  EXPECT_EQ(second.renders, 1);
};

TEST(GuiAddWindow, WorksThroughInterface) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);
  CW::Gui::iGui& interface = gui;

  interface.addWindow("window", makeWindow(counters));

  EXPECT_EQ(gui.windows.count("window"), 1u);
};

TEST(GuiDeleteWindow, RemovesWindowAndRunsItsDestroyCallback) {
  Counters counters;
  CW::Gui::GuiWindow window = makeWindow(counters);
  CW::Gui::Gui gui(&renderer, quiet);

  gui.addWindow("window", window);
  gui.deleteWindow("window");

  EXPECT_TRUE(gui.windows.empty());
  EXPECT_EQ(counters.destroys, 1);
};

TEST(GuiDeleteWindow, KeepsOtherWindows) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);

  gui.addWindow("first", makeWindow(counters));
  gui.addWindow("second", makeWindow(counters));
  gui.deleteWindow("first");

  EXPECT_EQ(gui.windows.size(), 1u);
  EXPECT_EQ(gui.windows.count("second"), 1u);
};

TEST(GuiDeleteWindow, UnknownNameDoesNothing) {
  CW::Gui::Gui gui(&renderer, quiet);

  EXPECT_NO_THROW(gui.deleteWindow("missing"));
  EXPECT_TRUE(gui.windows.empty());
};

TEST(GuiDeleteWindow, CanBeCalledTwice) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);

  gui.addWindow("window", makeWindow(counters));
  gui.deleteWindow("window");

  EXPECT_NO_THROW(gui.deleteWindow("window"));
};



// =============================
// ========= Workspace =========
// =============================
TEST(GuiSetWorkspace, ReplacesDefaultWorkspace) {
  CW::Gui::Gui gui(&renderer, quiet);
  int calls = 0;

  gui.setWorkspace([&](std::function<void()> render_windows) { calls++; });
  gui.render();

  EXPECT_EQ(calls, 1);
};

TEST(GuiSetWorkspace, WorkspaceControlsWhetherWindowsRender) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);
  gui.addWindow("window", makeWindow(counters));

  gui.setWorkspace([](std::function<void()> render_windows) {});
  gui.render();

  EXPECT_EQ(counters.renders, 0);

  gui.setWorkspace([](std::function<void()> render_windows) { render_windows(); });
  gui.render();

  EXPECT_EQ(counters.renders, 1);
};

TEST(GuiSetWorkspace, WorksThroughInterface) {
  CW::Gui::Gui gui(&renderer, quiet);
  CW::Gui::iGui& interface = gui;
  int calls = 0;

  interface.setWorkspace([&](std::function<void()> render_windows) { calls++; });
  interface.render();

  EXPECT_EQ(calls, 1);
};

TEST(GuiSetDefaultDockingWorkspace, RestoresDefaultWorkspace) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);
  gui.addWindow("window", makeWindow(counters));

  gui.setWorkspace([](std::function<void()> render_windows) {});
  gui.setDefaultDockingWorkspace();
  gui.render();

  EXPECT_EQ(counters.renders, 1);
};



// =============================
// ========== Render ===========
// =============================
TEST(GuiRender, WithoutWindowsDoesNotThrow) {
  CW::Gui::Gui gui(&renderer, quiet);

  EXPECT_NO_THROW(gui.render());
};

TEST(GuiRender, CallsWindowCallbackOncePerFrame) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);
  gui.addWindow("window", makeWindow(counters));

  gui.render();

  EXPECT_EQ(counters.renders, 1);
};

TEST(GuiRender, PassesRendererToWindows) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);
  gui.addWindow("window", makeWindow(counters));

  gui.render();

  EXPECT_EQ(counters.seen, static_cast<CW::Renderer::iRenderer*>(&renderer));
};

TEST(GuiRender, RendersEveryWindow) {
  Counters first;
  Counters second;
  CW::Gui::Gui gui(&renderer, quiet);
  gui.addWindow("first", makeWindow(first));
  gui.addWindow("second", makeWindow(second));

  gui.render();

  EXPECT_EQ(first.renders, 1);
  EXPECT_EQ(second.renders, 1);
};

TEST(GuiRender, SkipsDeletedWindows) {
  Counters first;
  Counters second;
  CW::Gui::Gui gui(&renderer, quiet);
  gui.addWindow("first", makeWindow(first));
  gui.addWindow("second", makeWindow(second));
  gui.deleteWindow("first");

  gui.render();

  EXPECT_EQ(first.renders, 0);
  EXPECT_EQ(second.renders, 1);
};

TEST(GuiRender, CanRenderRepeatedFrames) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);
  gui.addWindow("window", makeWindow(counters));

  gui.render();
  gui.render();
  gui.render();

  EXPECT_EQ(counters.renders, 3);
};

TEST(GuiRender, RunsWindowBodiesInsideTheirOwnImGuiWindow) {
  std::vector<std::string> names;
  bool inside_frame = true;

  CW::Gui::Gui gui(&renderer, quiet);

  for(const char* name : {"Alpha", "Beta"}) {
    gui.addWindow(name, CW::Gui::GuiWindow([&](CW::Renderer::iRenderer*) {
      inside_frame = inside_frame && ImGui::GetCurrentContext()->WithinFrameScope;
      names.push_back(ImGui::GetCurrentContext()->CurrentWindow->Name);
    }));
  };

  gui.render();

  std::sort(names.begin(), names.end());

  EXPECT_TRUE(inside_frame);
  EXPECT_EQ(names, (std::vector<std::string>{"Alpha", "Beta"}));
};

TEST(GuiRender, ProducesNoGLErrorOnCleanState) {
  Counters counters;
  CW::Gui::Gui gui(&renderer, quiet);
  gui.addWindow("window", makeWindow(counters));

  gui.render();
  while(glGetError() != GL_NO_ERROR);

  gui.render();

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};
