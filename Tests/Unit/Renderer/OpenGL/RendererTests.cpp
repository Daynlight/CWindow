// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

#define private public
#define protected public

#include "CWindow/Renderer/OpenGL/Renderer.h" 

#undef private
#undef protected



// the GL context comes from the shared global `renderer` defined in RendererContext.cpp
extern CW::Renderer::Renderer renderer;

namespace {

// saves the shared renderer's data and restores it, together with the GLFW state tests touch
struct RendererStateGuard {
  CW::Renderer::WindowData window;
  CW::Renderer::InputData input;

  RendererStateGuard() : window(renderer.windowData), input(renderer.inputData) {};

  ~RendererStateGuard() {
    glfwSetInputMode(renderer.window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    glfwSetWindowShouldClose(renderer.window, GLFW_FALSE);
    glfwSetWindowTitle(renderer.window, window.title.c_str());

    renderer.windowData = window;
    renderer.inputData = input;
  };
};

struct ViewportGuard {
  GLint saved[4];

  ViewportGuard() { glGetIntegerv(GL_VIEWPORT, saved); };
  ~ViewportGuard() { glViewport(saved[0], saved[1], saved[2], saved[3]); };
};

void clearGLErrors() {
  while(glGetError() != GL_NO_ERROR);
};

// 2x2 RGBA TGA
std::vector<unsigned char> tinyIcon() {
  std::vector<unsigned char> file(18, 0);

  file[2] = 2;
  file[12] = 2;
  file[14] = 2;
  file[16] = 32;
  file[17] = 0x28;

  for(int i = 0; i < 4; i++) {
    file.push_back(0);
    file.push_back(0);
    file.push_back(255);
    file.push_back(255);
  };

  return file;
};

struct TempFile {
  std::filesystem::path path;

  TempFile(const std::string& name, const std::vector<unsigned char>& bytes) {
    path = std::filesystem::temp_directory_path() / ("cw_renderer_" + name);

    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  };

  ~TempFile() {
    std::error_code error;
    std::filesystem::remove(path, error);
  };
};

};



// =============================
// ========== Traits ===========
// =============================
TEST(RendererTraits, ImplementsInterface) {
  EXPECT_TRUE((std::is_base_of<CW::Renderer::iRenderer, CW::Renderer::Renderer>::value));
};

TEST(RendererTraits, InterfaceIsAbstractWithVirtualDestructor) {
  EXPECT_TRUE(std::is_abstract<CW::Renderer::iRenderer>::value);
  EXPECT_TRUE(std::has_virtual_destructor<CW::Renderer::iRenderer>::value);
};

TEST(RendererTraits, IsNotCopyConstructible) {
  EXPECT_FALSE(std::is_copy_constructible<CW::Renderer::Renderer>::value);
};

TEST(RendererTraits, IsNotCopyAssignable) {
  EXPECT_FALSE(std::is_copy_assignable<CW::Renderer::Renderer>::value);
};



// =============================
// ========= Accessors =========
// =============================
TEST(RendererAccessors, WindowDataPointsToInternalData) {
  EXPECT_EQ(renderer.getWindowData(), &renderer.windowData);
};

TEST(RendererAccessors, InputDataPointsToInternalData) {
  EXPECT_EQ(renderer.getInputData(), &renderer.inputData);
};

TEST(RendererAccessors, GetWindowReturnsTheCurrentContext) {
  ASSERT_NE(renderer.getWindow(), nullptr);

  EXPECT_EQ(renderer.getWindow(), renderer.window);
  EXPECT_EQ(glfwGetCurrentContext(), renderer.getWindow());
};

TEST(RendererAccessors, CreatedRendererEnablesDepthTest) {
  GLint func = 0;
  glGetIntegerv(GL_DEPTH_FUNC, &func);

  EXPECT_EQ(glIsEnabled(GL_DEPTH_TEST), GL_TRUE);
  EXPECT_EQ(func, GL_LESS);
};



// =============================
// ====== setKeyboardBind ======
// =============================
TEST(RendererSetKeyboardBind, StoresKeyUnderActionName) {
  RendererStateGuard guard;

  renderer.setKeyboardBind("forward", 'W');

  ASSERT_EQ(renderer.inputData.keyboard_binds.count("forward"), 1u);
  EXPECT_EQ(renderer.inputData.keyboard_binds.at("forward"), "W");
};

TEST(RendererSetKeyboardBind, OverwritesExistingBind) {
  RendererStateGuard guard;

  renderer.setKeyboardBind("forward", 'W');
  renderer.setKeyboardBind("forward", 'Z');

  EXPECT_EQ(renderer.inputData.keyboard_binds.at("forward"), "Z");
};

TEST(RendererSetKeyboardBind, KeepsOtherBinds) {
  RendererStateGuard guard;

  renderer.setKeyboardBind("forward", 'W');
  renderer.setKeyboardBind("back", 'S');

  EXPECT_EQ(renderer.inputData.keyboard_binds.at("forward"), "W");
  EXPECT_EQ(renderer.inputData.keyboard_binds.at("back"), "S");
};

TEST(RendererSetKeyboardBind, BindFollowsPressedKey) {
  RendererStateGuard guard;

  renderer.setKeyboardBind("forward", 'W');

  renderer.inputData.keys_down.clear();
  EXPECT_FALSE(renderer.inputData.is_keyboard_bind_down("forward"));

  renderer.inputData.keys_down["W"] = true;
  EXPECT_TRUE(renderer.inputData.is_keyboard_bind_down("forward"));
};

TEST(RendererSetKeyboardBind, SpaceMatchesSpaceKeyName) {
  RendererStateGuard guard;

  renderer.setKeyboardBind("jump", ' ');
  renderer.inputData.keys_down[" "] = true;

  EXPECT_TRUE(renderer.inputData.is_keyboard_bind_down("jump"));
};



// =============================
// ========== Setters ==========
// =============================
TEST(RendererSetVsync, StoresValue) {
  RendererStateGuard guard;

  renderer.setVsync(false);
  EXPECT_FALSE(renderer.windowData.vsync);

  renderer.setVsync(true);
  EXPECT_TRUE(renderer.windowData.vsync);
};

TEST(RendererSetVsync, ProducesNoGLError) {
  RendererStateGuard guard;
  clearGLErrors();

  renderer.setVsync(false);
  renderer.setVsync(true);

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(RendererSetWindowTitle, StoresTitle) {
  RendererStateGuard guard;

  renderer.setWindowTitle("Renderer test title");

  EXPECT_EQ(renderer.windowData.title, "Renderer test title");
};

TEST(RendererSetWindowTitle, AcceptsEmptyTitle) {
  RendererStateGuard guard;

  EXPECT_NO_THROW(renderer.setWindowTitle(""));
  EXPECT_EQ(renderer.windowData.title, "");
};

TEST(RendererSetCursorVisibility, HiddenKeepsCursorOn) {
  RendererStateGuard guard;

  renderer.setCursorVisibility(false);

  EXPECT_FALSE(renderer.windowData.is_cursor_visible);
  EXPECT_TRUE(renderer.windowData.is_cursor_on);
  EXPECT_EQ(glfwGetInputMode(renderer.window, GLFW_CURSOR), GLFW_CURSOR_HIDDEN);
};

TEST(RendererSetCursorVisibility, VisibleRestoresNormalCursor) {
  RendererStateGuard guard;

  renderer.setCursorVisibility(false);
  renderer.setCursorVisibility(true);

  EXPECT_TRUE(renderer.windowData.is_cursor_visible);
  EXPECT_TRUE(renderer.windowData.is_cursor_on);
  EXPECT_EQ(glfwGetInputMode(renderer.window, GLFW_CURSOR), GLFW_CURSOR_NORMAL);
};

TEST(RendererSetCursorOn, OffDisablesCursor) {
  RendererStateGuard guard;

  renderer.setCursorOn(false);

  EXPECT_FALSE(renderer.windowData.is_cursor_on);
  EXPECT_FALSE(renderer.windowData.is_cursor_visible);
  EXPECT_EQ(glfwGetInputMode(renderer.window, GLFW_CURSOR), GLFW_CURSOR_DISABLED);
};

TEST(RendererSetCursorOn, OnRestoresNormalCursor) {
  RendererStateGuard guard;

  renderer.setCursorOn(false);
  renderer.setCursorOn(true);

  EXPECT_TRUE(renderer.windowData.is_cursor_on);
  EXPECT_TRUE(renderer.windowData.is_cursor_visible);
  EXPECT_EQ(glfwGetInputMode(renderer.window, GLFW_CURSOR), GLFW_CURSOR_NORMAL);
};

TEST(RendererClose, RequestsClose) {
  RendererStateGuard guard;
  renderer.windowData.should_close = false;

  renderer.close();

  EXPECT_TRUE(renderer.windowData.should_close);
};

TEST(RendererClose, StaysClosedAfterWindowEvents) {
  RendererStateGuard guard;

  renderer.close();
  renderer.windowEvents();

  EXPECT_TRUE(renderer.windowData.should_close);
};

TEST(RendererSetIcon, InvalidPathKeepsIcon) {
  RendererStateGuard guard;
  renderer.windowData.icon = "";

  renderer.setIcon((std::filesystem::temp_directory_path() / "cw_renderer_missing_icon.png").string());

  EXPECT_EQ(renderer.windowData.icon, "");
};

TEST(RendererSetIcon, ValidImageStoresPath) {
  RendererStateGuard guard;
  TempFile icon("icon.tga", tinyIcon());

  renderer.setIcon(icon.path.string());

  EXPECT_EQ(renderer.windowData.icon, icon.path.string());
};



// =============================
// ====== Frame functions ======
// =============================
TEST(RendererBeginFrame, SetsClearColor) {
  renderer.beginFrame();

  GLfloat color[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  glGetFloatv(GL_COLOR_CLEAR_VALUE, color);

  EXPECT_NEAR(color[0], 0.1f, 1e-6f);
  EXPECT_NEAR(color[1], 0.1f, 1e-6f);
  EXPECT_NEAR(color[2], 0.1f, 1e-6f);
  EXPECT_NEAR(color[3], 1.0f, 1e-6f);
};

TEST(RendererBeginFrame, ProducesNoGLError) {
  clearGLErrors();

  renderer.beginFrame();

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(RendererSwapBuffer, ProducesNoGLError) {
  clearGLErrors();

  EXPECT_NO_THROW(renderer.swapBuffer());
  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};



// =============================
// ======= windowEvents ========
// =============================
TEST(RendererWindowEvents, UpdatesSizeFromFramebuffer) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  renderer.windowData.width = 1;
  renderer.windowData.height = 1;

  renderer.windowEvents();

  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(renderer.window, &width, &height);

  EXPECT_EQ(renderer.windowData.width, static_cast<unsigned int>(width));
  EXPECT_EQ(renderer.windowData.height, static_cast<unsigned int>(height));
};

TEST(RendererWindowEvents, ViewportFollowsNewFramebufferSize) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  renderer.windowData.width = 3;
  renderer.windowData.height = 3;

  renderer.windowEvents();

  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(renderer.window, &width, &height);

  GLint current[4] = {-1, -1, -1, -1};
  glGetIntegerv(GL_VIEWPORT, current);

  EXPECT_EQ(current[2], width);
  EXPECT_EQ(current[3], height);
};

TEST(RendererWindowEvents, UpdatesPosition) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  renderer.windowEvents();

  int x = 0;
  int y = 0;
  glfwGetWindowPos(renderer.window, &x, &y);

  EXPECT_EQ(renderer.windowData.x, static_cast<unsigned int>(x));
  EXPECT_EQ(renderer.windowData.y, static_cast<unsigned int>(y));
};

TEST(RendererWindowEvents, MirrorsWindowAttributes) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  renderer.windowEvents();

  EXPECT_EQ(renderer.windowData.is_focused, glfwGetWindowAttrib(renderer.window, GLFW_FOCUSED) != 0);
  EXPECT_EQ(renderer.windowData.is_minimize, glfwGetWindowAttrib(renderer.window, GLFW_ICONIFIED) != 0);
  EXPECT_EQ(renderer.windowData.is_maximize, glfwGetWindowAttrib(renderer.window, GLFW_MAXIMIZED) != 0);
};

TEST(RendererWindowEvents, MirrorsWindowShouldClose) {
  RendererStateGuard guard;
  ViewportGuard viewport;
  renderer.windowData.should_close = false;

  glfwSetWindowShouldClose(renderer.window, GLFW_TRUE);
  renderer.windowEvents();

  EXPECT_TRUE(renderer.windowData.should_close);
};

TEST(RendererWindowEvents, MirrorsHiddenCursorMode) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  glfwSetInputMode(renderer.window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
  renderer.windowEvents();

  EXPECT_FALSE(renderer.windowData.is_cursor_visible);
  EXPECT_TRUE(renderer.windowData.is_cursor_on);
};

TEST(RendererWindowEvents, MirrorsNormalCursorMode) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  glfwSetInputMode(renderer.window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
  renderer.windowEvents();

  EXPECT_TRUE(renderer.windowData.is_cursor_visible);
  EXPECT_TRUE(renderer.windowData.is_cursor_on);
};

TEST(RendererWindowEvents, MeasuresDeltaTimeBetweenCalls) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  renderer.windowEvents();
  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  renderer.windowEvents();

  EXPECT_GE(renderer.windowData.delta_time, 0.015f);
  EXPECT_LT(renderer.windowData.delta_time, 5.0f);
};

TEST(RendererWindowEvents, ClearsKeysEveryFrame) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  renderer.inputData.keys_down["NOT_A_REAL_KEY"] = true;

  renderer.windowEvents();

  EXPECT_EQ(renderer.inputData.keys_down.count("NOT_A_REAL_KEY"), 0u);
};

TEST(RendererWindowEvents, PadPresenceMatchesGLFW) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  renderer.windowEvents();

  EXPECT_EQ(renderer.inputData.is_pad_present, glfwJoystickPresent(GLFW_JOYSTICK_1) != 0);
};

TEST(RendererWindowEvents, MissingPadZeroesPadState) {
  if(glfwJoystickPresent(GLFW_JOYSTICK_1)) GTEST_SKIP() << "a gamepad is connected";

  RendererStateGuard guard;
  ViewportGuard viewport;

  renderer.inputData.pad_move_x = 5.0f;
  renderer.inputData.pad_rt = 1.0f;
  renderer.inputData.pad_a = true;
  renderer.inputData.pad_d_up = true;

  renderer.windowEvents();

  EXPECT_FALSE(renderer.inputData.is_pad_present);
  EXPECT_EQ(renderer.inputData.pad_move_x, 0.0f);
  EXPECT_EQ(renderer.inputData.pad_rt, 0.0f);
  EXPECT_FALSE(renderer.inputData.pad_a);
  EXPECT_FALSE(renderer.inputData.pad_d_up);
};

TEST(RendererWindowEvents, ScrollCallbackOffsetsReachInputData) {
  RendererStateGuard guard;
  ViewportGuard viewport;

  GLFWscrollfun callback = glfwSetScrollCallback(renderer.window, nullptr);
  glfwSetScrollCallback(renderer.window, callback);

  if(!callback) GTEST_SKIP() << "no scroll callback installed (windowless renderer)";

  callback(renderer.window, 3.0, -4.0);
  renderer.windowEvents();

  EXPECT_EQ(renderer.inputData.mouse_scroll_x, 3);
  EXPECT_EQ(renderer.inputData.mouse_scroll_y, -4);

  renderer.windowEvents();

  EXPECT_EQ(renderer.inputData.mouse_scroll_x, 0);
  EXPECT_EQ(renderer.inputData.mouse_scroll_y, 0);
};
