// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <type_traits>

#include "CWindow/Macro.h"



TEST(MacroAPIWindow, IsGLFWWindow) {
  EXPECT_TRUE((std::is_same<APIWindow, GLFWwindow>::value));
};

TEST(MacroAPIWindow, PointerMatchesGLFWHandleType) {
  EXPECT_TRUE((std::is_same<APIWindow*, decltype(glfwGetCurrentContext())>::value));
};
