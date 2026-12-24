// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cmath>
#include <string>

#include <glm/gtc/matrix_transform.hpp>

#define private public
#define protected public

#include "CWindow/Renderer/OpenGL/FreeCamera/FreeCamera3D.h" 

#undef private
#undef protected



// the GL context comes from the shared global `renderer` defined in RendererContext.cpp
extern CW::Renderer::Renderer renderer;

namespace {

constexpr float eps = 1e-4f;

void expectNear(const glm::vec3& actual, const glm::vec3& expected) {
  EXPECT_NEAR(actual.x, expected.x, eps);
  EXPECT_NEAR(actual.y, expected.y, eps);
  EXPECT_NEAR(actual.z, expected.z, eps);
};

void expectFinite(const glm::vec3& value) {
  EXPECT_TRUE(std::isfinite(value.x));
  EXPECT_TRUE(std::isfinite(value.y));
  EXPECT_TRUE(std::isfinite(value.z));
};

// saves the shared renderer's data, gives the test a clean input and a 1 second frame, restores both afterwards
struct RendererStateGuard {
  CW::Renderer::WindowData window;
  CW::Renderer::InputData input;

  RendererStateGuard() : window(renderer.windowData), input(renderer.inputData) {
    renderer.windowData.delta_time = 1.0f;
    renderer.windowData.width = 800;
    renderer.windowData.height = 600;
    renderer.inputData.keys_down.clear();
    renderer.inputData.mouse_x = 0;
    renderer.inputData.mouse_y = 0;
  };

  ~RendererStateGuard() {
    renderer.windowData = window;
    renderer.inputData = input;
  };
};

void pressKey(const std::string& key) {
  renderer.inputData.keys_down[key] = true;
};

};



// =============================
// ======= Constructors ========
// =============================
TEST(FreeCamera3DConstructor, StoresPositionAndDirection) {
  RendererStateGuard guard;

  CW::Renderer::FreeCamera3D camera(&renderer, {1.0f, 2.0f, 3.0f}, {0.0f, 1.0f, 0.0f});

  expectNear(camera.position, {1.0f, 2.0f, 3.0f});
  expectNear(camera.direction, {0.0f, 1.0f, 0.0f});
};

TEST(FreeCamera3DConstructor, UsesDefaultPositionAndDirection) {
  RendererStateGuard guard;

  CW::Renderer::FreeCamera3D camera(&renderer);

  expectNear(camera.position, {0.0f, 0.0f, 0.0f});
  expectNear(camera.direction, {0.0f, 0.0f, 1.0f});
};

TEST(FreeCamera3DConstructor, StartsWithInactiveMouse) {
  RendererStateGuard guard;

  CW::Renderer::FreeCamera3D camera(&renderer);

  EXPECT_FALSE(camera.mouse_is_active);
};

TEST(FreeCamera3DConstructor, HasDefaultSensitivity) {
  RendererStateGuard guard;

  CW::Renderer::FreeCamera3D camera(&renderer);

  EXPECT_NEAR(camera.sensitivity, 0.1f, 1e-6f);
};



// =============================
// ========== Rotate ===========
// =============================
TEST(FreeCamera3DRotate, AddsScaledOffsetsToYawAndPitch) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);
  const float start_yaw = camera.yaw;
  const float start_pitch = camera.pitch;

  camera.rotate(10.0f, 20.0f);

  EXPECT_NEAR(camera.yaw, start_yaw + 1.0f, eps);
  EXPECT_NEAR(camera.pitch, start_pitch + 2.0f, eps);
};

TEST(FreeCamera3DRotate, AccumulatesAcrossCalls) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);
  const float start_yaw = camera.yaw;
  const float start_pitch = camera.pitch;

  camera.rotate(10.0f, 10.0f);
  camera.rotate(10.0f, 10.0f);

  EXPECT_NEAR(camera.yaw, start_yaw + 2.0f, eps);
  EXPECT_NEAR(camera.pitch, start_pitch + 2.0f, eps);
};

TEST(FreeCamera3DRotate, ClampsPitchLookingUp) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  camera.rotate(0.0f, 100000.0f);

  EXPECT_FLOAT_EQ(camera.pitch, 89.0f);
};

TEST(FreeCamera3DRotate, ClampsPitchLookingDown) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  camera.rotate(0.0f, -100000.0f);

  EXPECT_FLOAT_EQ(camera.pitch, -89.0f);
};

TEST(FreeCamera3DRotate, DoesNotClampYaw) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);
  const float start_yaw = camera.yaw;

  camera.rotate(10000.0f, 0.0f);

  EXPECT_NEAR(camera.yaw, start_yaw + 1000.0f, 1e-2f);
};

TEST(FreeCamera3DRotate, KeepsDirectionNormalized) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  for(int i = 0; i < 50; i++) {
    camera.rotate(37.0f, 11.0f);
    EXPECT_NEAR(glm::length(camera.direction), 1.0f, eps);
  };
};

TEST(FreeCamera3DRotate, NeverLooksStraightUpOrDown) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  camera.rotate(0.0f, 100000.0f);
  EXPECT_LT(camera.direction.y, 1.0f);

  camera.rotate(0.0f, -1000000.0f);
  EXPECT_GT(camera.direction.y, -1.0f);
};

TEST(FreeCamera3DRotate, FirstRotationKeepsDirectionFromConstructor) {
  RendererStateGuard guard;

  const glm::vec3 directions[] = {{0.0f, 0.0f, 1.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}};

  for(const glm::vec3& direction : directions) {
    CW::Renderer::FreeCamera3D camera(&renderer, {0.0f, 0.0f, 0.0f}, direction);

    camera.rotate(0.0f, 0.0f);

    expectNear(camera.direction, direction);
  };
};



// =============================
// ====== UpdateDirection ======
// =============================
TEST(FreeCamera3DUpdateDirection, MatchesYawAndPitch) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  camera.yaw = 0.0f;
  camera.pitch = 0.0f;
  camera.updateDirection();
  expectNear(camera.direction, {1.0f, 0.0f, 0.0f});

  camera.yaw = 90.0f;
  camera.updateDirection();
  expectNear(camera.direction, {0.0f, 0.0f, 1.0f});

  camera.yaw = 180.0f;
  camera.updateDirection();
  expectNear(camera.direction, {-1.0f, 0.0f, 0.0f});

  camera.yaw = 0.0f;
  camera.pitch = 45.0f;
  camera.updateDirection();
  expectNear(camera.direction, {std::sqrt(0.5f), std::sqrt(0.5f), 0.0f});

  camera.pitch = -45.0f;
  camera.updateDirection();
  expectNear(camera.direction, {std::sqrt(0.5f), -std::sqrt(0.5f), 0.0f});
};



// =============================
// ======= Transformation ======
// =============================
TEST(FreeCamera3DTransformation, EqualsProjectionTimesView) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {1.0f, 2.0f, 3.0f}, {0.0f, 0.0f, 1.0f});

  const glm::mat4 view = glm::lookAt(camera.position, camera.position + camera.direction, glm::vec3(0, 1, 0));
  const glm::mat4 projection = glm::perspective(glm::radians(80.0f), 800.0f / 600.0f, 0.1f, 100.0f);
  const glm::mat4 expected = projection * view;
  const glm::mat4 actual = camera.transformation(&renderer);

  for(int column = 0; column < 4; column++)
    for(int row = 0; row < 4; row++)
      EXPECT_NEAR(actual[column][row], expected[column][row], 1e-5f);
};

TEST(FreeCamera3DTransformation, FollowsWindowAspectRatio) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  renderer.windowData.width = 800;
  renderer.windowData.height = 600;
  const glm::mat4 wide = camera.transformation(&renderer);

  renderer.windowData.width = 600;
  renderer.windowData.height = 600;
  const glm::mat4 square = camera.transformation(&renderer);

  EXPECT_NE(wide[0][0], square[0][0]);
  EXPECT_EQ(wide[1][1], square[1][1]);
};

TEST(FreeCamera3DTransformation, PointInFrontIsCentredInsideClipVolume) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {1.0f, 2.0f, 3.0f}, {0.0f, 0.0f, 1.0f});

  const glm::vec4 clip = camera.transformation(&renderer) * glm::vec4(camera.position + camera.direction * 5.0f, 1.0f);

  ASSERT_GT(clip.w, 0.0f);
  EXPECT_NEAR(clip.x / clip.w, 0.0f, eps);
  EXPECT_NEAR(clip.y / clip.w, 0.0f, eps);
  EXPECT_LT(clip.z / clip.w, 1.0f);
};

TEST(FreeCamera3DTransformation, PointBehindIsOutsideClipVolume) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  const glm::vec4 clip = camera.transformation(&renderer) * glm::vec4(camera.position - camera.direction * 5.0f, 1.0f);

  EXPECT_LT(clip.w, 0.0f);
};

TEST(FreeCamera3DTransformation, PointBeyondFarPlaneIsClipped) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  const glm::vec4 clip = camera.transformation(&renderer) * glm::vec4(camera.position + camera.direction * 200.0f, 1.0f);

  EXPECT_GT(clip.z / clip.w, 1.0f);
};

TEST(FreeCamera3DTransformation, MovesWithCameraPosition) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  const glm::mat4 before = camera.transformation(&renderer);
  camera.position += glm::vec3(5.0f, 0.0f, 0.0f);
  const glm::mat4 after = camera.transformation(&renderer);

  EXPECT_NE(before[3][0], after[3][0]);
};

TEST(FreeCamera3DTransformation, ZeroHeightWindowStaysFinite) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  renderer.windowData.height = 0;

  const glm::mat4 matrix = camera.transformation(&renderer);

  for(int column = 0; column < 4; column++)
    for(int row = 0; row < 4; row++)
      EXPECT_TRUE(std::isfinite(matrix[column][row]));
};



// =============================
// ========== Event ============
// =============================
TEST(FreeCamera3DEvent, NoKeysDoNotMove) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {1.0f, 2.0f, 3.0f});

  camera.event(&renderer);

  expectNear(camera.position, {1.0f, 2.0f, 3.0f});
};

TEST(FreeCamera3DEvent, WMovesAlongDirection) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f});
  pressKey("W");

  camera.event(&renderer);

  expectNear(camera.position, {0.0f, 0.0f, 1.1f});
};

TEST(FreeCamera3DEvent, SMovesAgainstDirection) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f});
  pressKey("S");

  camera.event(&renderer);

  expectNear(camera.position, {0.0f, 0.0f, -1.1f});
};

TEST(FreeCamera3DEvent, DMovesRight) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f});
  pressKey("D");

  camera.event(&renderer);

  const glm::vec3 right = glm::normalize(glm::cross(camera.direction, glm::vec3(0, 1, 0)));

  expectNear(camera.position, right * 1.1f);
  EXPECT_NEAR(glm::dot(camera.position, camera.direction), 0.0f, eps);
};

TEST(FreeCamera3DEvent, AMovesLeft) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f});
  pressKey("A");

  camera.event(&renderer);

  const glm::vec3 right = glm::normalize(glm::cross(camera.direction, glm::vec3(0, 1, 0)));

  expectNear(camera.position, -right * 1.1f);
};

TEST(FreeCamera3DEvent, OppositeKeysCancelOut) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {1.0f, 2.0f, 3.0f});
  pressKey("W");
  pressKey("S");
  pressKey("A");
  pressKey("D");

  camera.event(&renderer);

  expectNear(camera.position, {1.0f, 2.0f, 3.0f});
};

TEST(FreeCamera3DEvent, MovementScalesWithDeltaTime) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f});
  pressKey("W");

  renderer.windowData.delta_time = 0.5f;
  camera.event(&renderer);

  expectNear(camera.position, {0.0f, 0.0f, 0.55f});
};

TEST(FreeCamera3DEvent, ZeroDeltaTimeDoesNotMove) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {1.0f, 2.0f, 3.0f});
  pressKey("W");

  renderer.windowData.delta_time = 0.0f;
  camera.event(&renderer);

  expectNear(camera.position, {1.0f, 2.0f, 3.0f});
};

TEST(FreeCamera3DEvent, ReleasedKeyDoesNotMove) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {1.0f, 2.0f, 3.0f});
  renderer.inputData.keys_down["W"] = false;

  camera.event(&renderer);

  expectNear(camera.position, {1.0f, 2.0f, 3.0f});
};

TEST(FreeCamera3DEvent, LookingStraightUpDoesNotProduceNaN) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f});
  pressKey("D");

  camera.event(&renderer);

  expectFinite(camera.position);
};

TEST(FreeCamera3DEvent, FirstEventDoesNotRotate) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);
  const float start_yaw = camera.yaw;
  const float start_pitch = camera.pitch;

  renderer.inputData.mouse_x = 500;
  renderer.inputData.mouse_y = 300;
  camera.event(&renderer);

  EXPECT_FLOAT_EQ(camera.yaw, start_yaw);
  EXPECT_FLOAT_EQ(camera.pitch, start_pitch);
};

TEST(FreeCamera3DEvent, FirstEventActivatesMouse) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  camera.event(&renderer);

  EXPECT_TRUE(camera.mouse_is_active);
};

TEST(FreeCamera3DEvent, SecondEventRotatesByMouseDelta) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);
  const float start_yaw = camera.yaw;
  const float start_pitch = camera.pitch;

  camera.event(&renderer);

  renderer.inputData.mouse_x = 10;
  renderer.inputData.mouse_y = -10;
  camera.event(&renderer);

  EXPECT_NEAR(camera.yaw, start_yaw + 1.0f, eps);
  EXPECT_NEAR(camera.pitch, start_pitch + 1.0f, eps);
};

TEST(FreeCamera3DEvent, MovingMouseUpLooksUp) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  camera.event(&renderer);

  renderer.inputData.mouse_y = -20;
  camera.event(&renderer);

  EXPECT_GT(camera.pitch, 0.0f);
};

TEST(FreeCamera3DEvent, MovingMouseRightTurnsRight) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  camera.event(&renderer);

  renderer.inputData.mouse_x = 20;
  camera.event(&renderer);

  EXPECT_GT(camera.yaw, 0.0f);
};

TEST(FreeCamera3DEvent, StoresLastMousePosition) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  renderer.inputData.mouse_x = 42;
  renderer.inputData.mouse_y = 24;
  camera.event(&renderer);

  EXPECT_FLOAT_EQ(camera.lastMouseX, 42.0f);
  EXPECT_FLOAT_EQ(camera.lastMouseY, 24.0f);
};

TEST(FreeCamera3DEvent, StillMouseDoesNotRotate) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);
  const float start_yaw = camera.yaw;
  const float start_pitch = camera.pitch;

  renderer.inputData.mouse_x = 100;
  renderer.inputData.mouse_y = 100;
  camera.event(&renderer);
  camera.event(&renderer);
  camera.event(&renderer);

  EXPECT_FLOAT_EQ(camera.yaw, start_yaw);
  EXPECT_FLOAT_EQ(camera.pitch, start_pitch);
};

TEST(FreeCamera3DEvent, RotationUpdatesDirection) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  camera.event(&renderer);

  renderer.inputData.mouse_x = 900;
  camera.event(&renderer);

  expectNear(camera.direction, {std::cos(glm::radians(camera.yaw)), 0.0f, std::sin(glm::radians(camera.yaw))});
};



// =============================
// ========= ResetMouse ========
// =============================
TEST(FreeCamera3DResetMouse, DeactivatesMouse) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);

  camera.event(&renderer);
  ASSERT_TRUE(camera.mouse_is_active);

  camera.resetMouse();

  EXPECT_FALSE(camera.mouse_is_active);
};

TEST(FreeCamera3DResetMouse, SkipsRotationOfNextEvent) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);
  const float start_yaw = camera.yaw;
  const float start_pitch = camera.pitch;

  camera.event(&renderer);
  camera.resetMouse();

  renderer.inputData.mouse_x = 500;
  renderer.inputData.mouse_y = 500;
  camera.event(&renderer);

  EXPECT_FLOAT_EQ(camera.yaw, start_yaw);
  EXPECT_FLOAT_EQ(camera.pitch, start_pitch);
};

TEST(FreeCamera3DResetMouse, RotationResumesAfterSkippedEvent) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer);
  const float start_yaw = camera.yaw;

  camera.event(&renderer);
  camera.resetMouse();

  renderer.inputData.mouse_x = 500;
  camera.event(&renderer);

  renderer.inputData.mouse_x = 510;
  camera.event(&renderer);

  EXPECT_NEAR(camera.yaw, start_yaw + 1.0f, eps);
};

TEST(FreeCamera3DResetMouse, KeepsPositionAndDirection) {
  RendererStateGuard guard;
  CW::Renderer::FreeCamera3D camera(&renderer, {1.0f, 2.0f, 3.0f}, {0.0f, 0.0f, 1.0f});

  camera.resetMouse();

  expectNear(camera.position, {1.0f, 2.0f, 3.0f});
  expectNear(camera.direction, {0.0f, 0.0f, 1.0f});
};
