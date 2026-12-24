// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cstring>
#include <new>

#include "CWindow/Renderer/Shared/Data/InputData.h"



namespace {

unsigned char byteOf(const bool& value) {
  return *reinterpret_cast<const unsigned char*>(&value);
};

// default-initialized InputData placed in memory filled with 0xFF,
// so members without an initializer show up as non-zero
struct DirtyInputData {
  alignas(CW::Renderer::InputData) unsigned char storage[sizeof(CW::Renderer::InputData)];
  CW::Renderer::InputData* data;

  DirtyInputData() {
    std::memset(storage, 0xFF, sizeof(storage));
    data = new (storage) CW::Renderer::InputData;
  };

  ~DirtyInputData() {
    data->~InputData();
  };
};

};



// =============================
// ========= Defaults ==========
// =============================
TEST(InputDataDefaults, MouseFieldsStartZeroed) {
  DirtyInputData dirty;

  EXPECT_EQ(dirty.data->mouse_x, 0);
  EXPECT_EQ(dirty.data->mouse_y, 0);
  EXPECT_EQ(dirty.data->mouse_scroll_x, 0);
  EXPECT_EQ(dirty.data->mouse_scroll_y, 0);
};

TEST(InputDataDefaults, MouseButtonsStartReleased) {
  DirtyInputData dirty;

  EXPECT_EQ(byteOf(dirty.data->scroll_is_down), 0);
  EXPECT_EQ(byteOf(dirty.data->left_mouse_button_is_down), 0);
  EXPECT_EQ(byteOf(dirty.data->right_mouse_button_is_down), 0);
  EXPECT_EQ(byteOf(dirty.data->back_mouse_button_is_down), 0);
  EXPECT_EQ(byteOf(dirty.data->forward_mouse_button_is_down), 0);
};

TEST(InputDataDefaults, PadAxesStartZeroed) {
  DirtyInputData dirty;

  EXPECT_EQ(byteOf(dirty.data->is_pad_present), 0);
  EXPECT_EQ(dirty.data->pad_move_x, 0.0f);
  EXPECT_EQ(dirty.data->pad_move_y, 0.0f);
  EXPECT_EQ(dirty.data->pad_view_x, 0.0f);
  EXPECT_EQ(dirty.data->pad_view_y, 0.0f);
  EXPECT_EQ(dirty.data->pad_rt, 0.0f);
  EXPECT_EQ(dirty.data->pad_lt, 0.0f);
};

TEST(InputDataDefaults, PadButtonsStartReleased) {
  DirtyInputData dirty;

  EXPECT_EQ(byteOf(dirty.data->pad_move_down), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_view_down), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_rb), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_lb), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_x), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_a), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_b), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_y), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_d_left), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_d_right), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_d_up), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_d_down), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_guide), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_share), 0);
  EXPECT_EQ(byteOf(dirty.data->pad_menu), 0);
};

TEST(InputDataDefaults, MapsStartEmpty) {
  CW::Renderer::InputData input;

  EXPECT_TRUE(input.keys_down.empty());
  EXPECT_TRUE(input.keyboard_binds.empty());
};

TEST(InputDataDefaults, ValueInitializationZeroesEverything) {
  CW::Renderer::InputData input{};

  EXPECT_EQ(input.mouse_x, 0);
  EXPECT_EQ(input.mouse_scroll_y, 0);
  EXPECT_FALSE(input.left_mouse_button_is_down);
  EXPECT_FALSE(input.is_pad_present);
  EXPECT_EQ(input.pad_move_x, 0.0f);
  EXPECT_FALSE(input.pad_menu);
};



// =============================
// ======== is_key_down ========
// =============================
TEST(InputDataIsKeyDown, UnknownKeyIsNotDown) {
  CW::Renderer::InputData input{};

  EXPECT_FALSE(input.is_key_down("W"));
};

TEST(InputDataIsKeyDown, PressedKeyIsDown) {
  CW::Renderer::InputData input{};
  input.keys_down["W"] = true;

  EXPECT_TRUE(input.is_key_down("W"));
};

TEST(InputDataIsKeyDown, ReleasedEntryIsNotDown) {
  CW::Renderer::InputData input{};
  input.keys_down["W"] = false;

  EXPECT_FALSE(input.is_key_down("W"));
};

TEST(InputDataIsKeyDown, OtherKeysAreUnaffected) {
  CW::Renderer::InputData input{};
  input.keys_down["W"] = true;

  EXPECT_FALSE(input.is_key_down("S"));
};

TEST(InputDataIsKeyDown, KeyNamesAreCaseSensitive) {
  CW::Renderer::InputData input{};
  input.keys_down["W"] = true;

  EXPECT_FALSE(input.is_key_down("w"));
};

TEST(InputDataIsKeyDown, EmptyNameIsNotDown) {
  CW::Renderer::InputData input{};

  EXPECT_FALSE(input.is_key_down(""));
};

TEST(InputDataIsKeyDown, DoesNotInsertMissingKeys) {
  CW::Renderer::InputData input{};

  input.is_key_down("W");

  EXPECT_TRUE(input.keys_down.empty());
};

TEST(InputDataIsKeyDown, WorksOnConstObject) {
  CW::Renderer::InputData input{};
  input.keys_down["ESC"] = true;

  const CW::Renderer::InputData& view = input;

  EXPECT_TRUE(view.is_key_down("ESC"));
};



// =============================
// ===== is_keyboard_bind ======
// =============================
TEST(InputDataKeyboardBind, UnknownBindIsNotDown) {
  CW::Renderer::InputData input{};

  EXPECT_FALSE(input.is_keyboard_bind_down("jump"));
};

TEST(InputDataKeyboardBind, BindFollowsItsKey) {
  CW::Renderer::InputData input{};
  input.keyboard_binds["jump"] = " ";

  EXPECT_FALSE(input.is_keyboard_bind_down("jump"));

  input.keys_down[" "] = true;

  EXPECT_TRUE(input.is_keyboard_bind_down("jump"));
};

TEST(InputDataKeyboardBind, ReleasedKeyReleasesBind) {
  CW::Renderer::InputData input{};
  input.keyboard_binds["jump"] = " ";
  input.keys_down[" "] = true;
  input.keys_down[" "] = false;

  EXPECT_FALSE(input.is_keyboard_bind_down("jump"));
};

TEST(InputDataKeyboardBind, RebindingChangesTheKey) {
  CW::Renderer::InputData input{};
  input.keyboard_binds["forward"] = "W";
  input.keys_down["W"] = true;

  ASSERT_TRUE(input.is_keyboard_bind_down("forward"));

  input.keyboard_binds["forward"] = "UP";

  EXPECT_FALSE(input.is_keyboard_bind_down("forward"));

  input.keys_down["UP"] = true;

  EXPECT_TRUE(input.is_keyboard_bind_down("forward"));
};

TEST(InputDataKeyboardBind, SeveralActionsCanShareOneKey) {
  CW::Renderer::InputData input{};
  input.keyboard_binds["fire"] = "LCTRL";
  input.keyboard_binds["crouch"] = "LCTRL";
  input.keys_down["LCTRL"] = true;

  EXPECT_TRUE(input.is_keyboard_bind_down("fire"));
  EXPECT_TRUE(input.is_keyboard_bind_down("crouch"));
};

TEST(InputDataKeyboardBind, DoesNotInsertMissingBinds) {
  CW::Renderer::InputData input{};

  input.is_keyboard_bind_down("jump");

  EXPECT_TRUE(input.keyboard_binds.empty());
};
