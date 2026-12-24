// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <vector>
#include <type_traits>

#define private public
#define protected public

#include "CWindow/Renderer/OpenGL/Framebuffer/Framebuffer.h"

#undef private
#undef protected



namespace {
GLint boundFramebuffer() {
  GLint current = -1;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &current);
  return current;
};

GLint boundTexture() {
  GLint current = -1;
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &current);
  return current;
};

GLint attachmentName(GLuint fbo, GLenum attachment) {
  GLint name = -1;

  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER, attachment, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &name);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  return name;
};

GLenum framebufferStatus(GLuint fbo) {
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  return status;
};

GLint textureLevelParameter(GLuint texture, GLenum parameter) {
  GLint value = -1;

  glBindTexture(GL_TEXTURE_2D, texture);
  glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, parameter, &value);
  glBindTexture(GL_TEXTURE_2D, 0);

  return value;
};

GLint textureParameter(GLuint texture, GLenum parameter) {
  GLint value = -1;

  glBindTexture(GL_TEXTURE_2D, texture);
  glGetTexParameteriv(GL_TEXTURE_2D, parameter, &value);
  glBindTexture(GL_TEXTURE_2D, 0);

  return value;
};

// bind() calls glViewport, so every test that binds restores the old viewport
struct ViewportGuard {
  GLint saved[4];

  ViewportGuard() { glGetIntegerv(GL_VIEWPORT, saved); };
  ~ViewportGuard() { glViewport(saved[0], saved[1], saved[2], saved[3]); };
};

};



// =============================
// ======= Constructors ========
// =============================
TEST(FramebufferDefaultConstructor, InitializesAsEmpty) {
  CW::Renderer::Framebuffer framebuffer;

  EXPECT_EQ(framebuffer.fboID, 0u);
  EXPECT_EQ(framebuffer.colorTextureID, 0u);
  EXPECT_EQ(framebuffer.depthTextureID, 0u);

  // requires `int width = 0, height = 0;` in the header
  EXPECT_EQ(framebuffer.width, 0);
  EXPECT_EQ(framebuffer.height, 0);
};

TEST(FramebufferConstructor, StoresSize) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(framebuffer.width, 64);
  EXPECT_EQ(framebuffer.height, 32);
};

TEST(FramebufferConstructor, CreatesGPUObjects) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_NE(framebuffer.fboID, 0u);
  EXPECT_NE(framebuffer.colorTextureID, 0u);
  EXPECT_NE(framebuffer.depthTextureID, 0u);

  EXPECT_EQ(glIsFramebuffer(framebuffer.fboID), GL_TRUE);
  EXPECT_EQ(glIsTexture(framebuffer.colorTextureID), GL_TRUE);
  EXPECT_EQ(glIsTexture(framebuffer.depthTextureID), GL_TRUE);
};

TEST(FramebufferConstructor, IsComplete) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(framebufferStatus(framebuffer.fboID), static_cast<GLenum>(GL_FRAMEBUFFER_COMPLETE));
};

TEST(FramebufferConstructor, LeavesFramebufferUnbound) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(boundFramebuffer(), 0);
};

TEST(FramebufferTraits, IsMoveOnly) {
  EXPECT_FALSE(std::is_copy_constructible<CW::Renderer::Framebuffer>::value);
  EXPECT_FALSE(std::is_copy_assignable<CW::Renderer::Framebuffer>::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<CW::Renderer::Framebuffer>::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<CW::Renderer::Framebuffer>::value);
};

TEST(FramebufferDestructor, DeletesGPUObjects) {
  GLuint fbo;
  GLuint color;
  GLuint depth;

  {
    CW::Renderer::Framebuffer framebuffer(64, 32);

    fbo = framebuffer.fboID;
    color = framebuffer.colorTextureID;
    depth = framebuffer.depthTextureID;

    ASSERT_EQ(glIsFramebuffer(fbo), GL_TRUE);
    ASSERT_EQ(glIsTexture(color), GL_TRUE);
    ASSERT_EQ(glIsTexture(depth), GL_TRUE);
  };

  EXPECT_EQ(glIsFramebuffer(fbo), GL_FALSE);
  EXPECT_EQ(glIsTexture(color), GL_FALSE);
  EXPECT_EQ(glIsTexture(depth), GL_FALSE);
};

TEST(FramebufferDestructor, DefaultConstructedDoesNotTouchGL) {
  while(glGetError() != GL_NO_ERROR);

  {
    CW::Renderer::Framebuffer framebuffer;
  };

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

// move
TEST(FramebufferMoveConstructor, TransfersGPUObjects) {
  CW::Renderer::Framebuffer source(64, 32);

  const GLuint fbo = source.fboID;
  const GLuint color = source.colorTextureID;
  const GLuint depth = source.depthTextureID;

  CW::Renderer::Framebuffer moved(std::move(source));

  EXPECT_EQ(moved.fboID, fbo);
  EXPECT_EQ(moved.colorTextureID, color);
  EXPECT_EQ(moved.depthTextureID, depth);
  EXPECT_EQ(moved.width, 64);
  EXPECT_EQ(moved.height, 32);

  EXPECT_EQ(source.fboID, 0u);
  EXPECT_EQ(source.colorTextureID, 0u);
  EXPECT_EQ(source.depthTextureID, 0u);

  EXPECT_EQ(glIsFramebuffer(fbo), GL_TRUE);
  EXPECT_EQ(glIsTexture(color), GL_TRUE);
  EXPECT_EQ(glIsTexture(depth), GL_TRUE);
};

TEST(FramebufferMoveConstructor, DestroyingMovedFromDoesNotDeleteObjects) {
  GLuint fbo;
  GLuint color;
  GLuint depth;

  CW::Renderer::Framebuffer moved;

  {
    CW::Renderer::Framebuffer source(64, 32);

    fbo = source.fboID;
    color = source.colorTextureID;
    depth = source.depthTextureID;

    moved = std::move(source);
  };

  EXPECT_EQ(glIsFramebuffer(fbo), GL_TRUE);
  EXPECT_EQ(glIsTexture(color), GL_TRUE);
  EXPECT_EQ(glIsTexture(depth), GL_TRUE);
};

TEST(FramebufferMoveAssignment, DeletesTargetAndTransfersSourceObjects) {
  CW::Renderer::Framebuffer source(64, 32);
  CW::Renderer::Framebuffer target(16, 16);

  const GLuint source_fbo = source.fboID;
  const GLuint source_color = source.colorTextureID;
  const GLuint source_depth = source.depthTextureID;

  const GLuint target_fbo = target.fboID;
  const GLuint target_color = target.colorTextureID;
  const GLuint target_depth = target.depthTextureID;

  target = std::move(source);

  EXPECT_EQ(glIsFramebuffer(target_fbo), GL_FALSE);
  EXPECT_EQ(glIsTexture(target_color), GL_FALSE);
  EXPECT_EQ(glIsTexture(target_depth), GL_FALSE);

  EXPECT_EQ(target.fboID, source_fbo);
  EXPECT_EQ(target.colorTextureID, source_color);
  EXPECT_EQ(target.depthTextureID, source_depth);
  EXPECT_EQ(target.width, 64);
  EXPECT_EQ(target.height, 32);

  EXPECT_EQ(source.fboID, 0u);
  EXPECT_EQ(source.colorTextureID, 0u);
  EXPECT_EQ(source.depthTextureID, 0u);

  EXPECT_EQ(glIsFramebuffer(source_fbo), GL_TRUE);
};

TEST(FramebufferMoveAssignment, SelfAssignmentKeepsObjects) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  const GLuint fbo = framebuffer.fboID;

  CW::Renderer::Framebuffer& alias = framebuffer;
  framebuffer = std::move(alias);

  EXPECT_EQ(framebuffer.fboID, fbo);
  EXPECT_EQ(glIsFramebuffer(fbo), GL_TRUE);
};



// =============================
// ======== Attachments ========
// =============================
TEST(FramebufferAttachments, ColorAttachmentIsColorTexture) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(static_cast<GLuint>(attachmentName(framebuffer.fboID, GL_COLOR_ATTACHMENT0)), framebuffer.colorTextureID);
};

TEST(FramebufferAttachments, DepthAttachmentIsDepthTexture) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(static_cast<GLuint>(attachmentName(framebuffer.fboID, GL_DEPTH_ATTACHMENT)), framebuffer.depthTextureID);
};

TEST(FramebufferAttachments, ColorTextureHasCorrectSizeAndFormat) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(textureLevelParameter(framebuffer.colorTextureID, GL_TEXTURE_WIDTH), 64);
  EXPECT_EQ(textureLevelParameter(framebuffer.colorTextureID, GL_TEXTURE_HEIGHT), 32);
  EXPECT_EQ(textureLevelParameter(framebuffer.colorTextureID, GL_TEXTURE_INTERNAL_FORMAT), GL_RGBA8);
};

TEST(FramebufferAttachments, DepthTextureHasCorrectSizeAndFormat) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(textureLevelParameter(framebuffer.depthTextureID, GL_TEXTURE_WIDTH), 64);
  EXPECT_EQ(textureLevelParameter(framebuffer.depthTextureID, GL_TEXTURE_HEIGHT), 32);
  EXPECT_EQ(textureLevelParameter(framebuffer.depthTextureID, GL_TEXTURE_INTERNAL_FORMAT), GL_DEPTH_COMPONENT24);
};

TEST(FramebufferAttachments, ColorTextureUsesLinearFilter) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(textureParameter(framebuffer.colorTextureID, GL_TEXTURE_MIN_FILTER), GL_LINEAR);
  EXPECT_EQ(textureParameter(framebuffer.colorTextureID, GL_TEXTURE_MAG_FILTER), GL_LINEAR);
};

TEST(FramebufferAttachments, DepthTextureUsesNearestFilter) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(textureParameter(framebuffer.depthTextureID, GL_TEXTURE_MIN_FILTER), GL_NEAREST);
  EXPECT_EQ(textureParameter(framebuffer.depthTextureID, GL_TEXTURE_MAG_FILTER), GL_NEAREST);
};

TEST(FramebufferGetters, ReturnTextureHandles) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_EQ(framebuffer.getColorTexture(), framebuffer.colorTextureID);
  EXPECT_EQ(framebuffer.getDepthTexture(), framebuffer.depthTextureID);
  EXPECT_NE(framebuffer.getColorTexture(), 0u);
  EXPECT_NE(framebuffer.getDepthTexture(), 0u);
};

TEST(FramebufferGetters, DefaultConstructedReturnsZero) {
  CW::Renderer::Framebuffer framebuffer;

  EXPECT_EQ(framebuffer.getColorTexture(), 0u);
  EXPECT_EQ(framebuffer.getDepthTexture(), 0u);
};



// =============================
// ========== Rescale ==========
// =============================
TEST(FramebufferRescale, StoresNewSize) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.rescale(128, 96);

  EXPECT_EQ(framebuffer.width, 128);
  EXPECT_EQ(framebuffer.height, 96);
};

TEST(FramebufferRescale, RecreatesAttachmentsWithNewSize) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.rescale(128, 96);

  EXPECT_EQ(textureLevelParameter(framebuffer.colorTextureID, GL_TEXTURE_WIDTH), 128);
  EXPECT_EQ(textureLevelParameter(framebuffer.colorTextureID, GL_TEXTURE_HEIGHT), 96);
  EXPECT_EQ(textureLevelParameter(framebuffer.depthTextureID, GL_TEXTURE_WIDTH), 128);
  EXPECT_EQ(textureLevelParameter(framebuffer.depthTextureID, GL_TEXTURE_HEIGHT), 96);
};

TEST(FramebufferRescale, StaysComplete) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.rescale(128, 96);

  EXPECT_EQ(framebufferStatus(framebuffer.fboID), static_cast<GLenum>(GL_FRAMEBUFFER_COMPLETE));
  EXPECT_EQ(static_cast<GLuint>(attachmentName(framebuffer.fboID, GL_COLOR_ATTACHMENT0)), framebuffer.colorTextureID);
  EXPECT_EQ(static_cast<GLuint>(attachmentName(framebuffer.fboID, GL_DEPTH_ATTACHMENT)), framebuffer.depthTextureID);
};

TEST(FramebufferRescale, DeletesPreviousObjects) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  const GLuint old_fbo = framebuffer.fboID;
  const GLuint old_color = framebuffer.colorTextureID;
  const GLuint old_depth = framebuffer.depthTextureID;

  framebuffer.rescale(128, 96);

  // the driver may reuse the freed names, so only check the ones that differ
  if(framebuffer.fboID != old_fbo)
    EXPECT_EQ(glIsFramebuffer(old_fbo), GL_FALSE);
  if(framebuffer.colorTextureID != old_color)
    EXPECT_EQ(glIsTexture(old_color), GL_FALSE);
  if(framebuffer.depthTextureID != old_depth)
    EXPECT_EQ(glIsTexture(old_depth), GL_FALSE);

  EXPECT_EQ(glIsFramebuffer(framebuffer.fboID), GL_TRUE);
};

TEST(FramebufferRescale, WorksOnDefaultConstructed) {
  CW::Renderer::Framebuffer framebuffer;

  framebuffer.rescale(64, 32);

  EXPECT_NE(framebuffer.fboID, 0u);
  EXPECT_EQ(framebufferStatus(framebuffer.fboID), static_cast<GLenum>(GL_FRAMEBUFFER_COMPLETE));
};

TEST(FramebufferRescale, CanBeCalledMultipleTimes) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.rescale(32, 32);
  framebuffer.rescale(128, 64);
  framebuffer.rescale(64, 32);

  EXPECT_EQ(framebufferStatus(framebuffer.fboID), static_cast<GLenum>(GL_FRAMEBUFFER_COMPLETE));
  EXPECT_EQ(textureLevelParameter(framebuffer.colorTextureID, GL_TEXTURE_WIDTH), 64);
};

TEST(FramebufferRescale, LeavesFramebufferUnbound) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.rescale(128, 96);

  EXPECT_EQ(boundFramebuffer(), 0);
};

TEST(FramebufferRescale, LeavesTextureUnbound) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.rescale(128, 96);

  EXPECT_EQ(boundTexture(), 0);
};

TEST(FramebufferRescale, ProducesNoGLError) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  while(glGetError() != GL_NO_ERROR);

  framebuffer.rescale(128, 96);

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};



// =============================
// ======= Bind/Unbind =========
// =============================
TEST(FramebufferBind, BindsFramebuffer) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.bind();

  EXPECT_EQ(static_cast<GLuint>(boundFramebuffer()), framebuffer.fboID);

  framebuffer.unbind();
};

TEST(FramebufferBind, SetsViewportToFramebufferSize) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.bind();

  GLint viewport[4] = {-1, -1, -1, -1};
  glGetIntegerv(GL_VIEWPORT, viewport);

  EXPECT_EQ(viewport[0], 0);
  EXPECT_EQ(viewport[1], 0);
  EXPECT_EQ(viewport[2], 64);
  EXPECT_EQ(viewport[3], 32);

  framebuffer.unbind();
};

TEST(FramebufferBind, UsesNewSizeAfterRescale) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.rescale(128, 96);
  framebuffer.bind();

  GLint viewport[4] = {-1, -1, -1, -1};
  glGetIntegerv(GL_VIEWPORT, viewport);

  EXPECT_EQ(viewport[2], 128);
  EXPECT_EQ(viewport[3], 96);

  framebuffer.unbind();
};

TEST(FramebufferBind, ProducesNoGLError) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(64, 32);

  while(glGetError() != GL_NO_ERROR);

  framebuffer.bind();

  EXPECT_EQ(glGetError(), GL_NO_ERROR);

  framebuffer.unbind();
};

TEST(FramebufferBind, DefaultConstructedBindsDefaultFramebuffer) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer;

  while(glGetError() != GL_NO_ERROR);

  framebuffer.bind();

  EXPECT_EQ(boundFramebuffer(), 0);
  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(FramebufferUnbind, BindsDefaultFramebuffer) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.bind();

  ASSERT_NE(boundFramebuffer(), 0);

  framebuffer.unbind();

  EXPECT_EQ(boundFramebuffer(), 0);
};

TEST(FramebufferUnbind, WorksWithoutBind) {
  CW::Renderer::Framebuffer framebuffer(64, 32);

  EXPECT_NO_THROW(framebuffer.unbind());
  EXPECT_EQ(boundFramebuffer(), 0);
};



// =============================
// ======= With rendering ======
// =============================
TEST(FramebufferRender, ClearedColorIsStoredInColorTexture) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(8, 8);

  framebuffer.bind();
  glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  framebuffer.unbind();

  std::vector<unsigned char> pixels(8 * 8 * 4);

  glBindTexture(GL_TEXTURE_2D, framebuffer.colorTextureID);
  glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
  glBindTexture(GL_TEXTURE_2D, 0);

  for(size_t i = 0; i < pixels.size(); i += 4) {
    ASSERT_EQ(pixels[i + 0], 255);
    ASSERT_EQ(pixels[i + 1], 0);
    ASSERT_EQ(pixels[i + 2], 0);
    ASSERT_EQ(pixels[i + 3], 255);
  };
};

TEST(FramebufferRender, ClearedDepthIsStoredInDepthTexture) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(8, 8);

  framebuffer.bind();
  glClearDepth(0.5);
  glClear(GL_DEPTH_BUFFER_BIT);
  framebuffer.unbind();

  glClearDepth(1.0);

  std::vector<float> depth(8 * 8);

  glBindTexture(GL_TEXTURE_2D, framebuffer.depthTextureID);
  glGetTexImage(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
  glBindTexture(GL_TEXTURE_2D, 0);

  for(float value : depth)
    ASSERT_NEAR(value, 0.5f, 1e-5f);
};

TEST(FramebufferRender, RescaleDropsOldContent) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(8, 8);

  framebuffer.bind();
  glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  framebuffer.unbind();

  framebuffer.rescale(4, 4);

  // the new texture has no content uploaded, only its size is guaranteed
  EXPECT_EQ(textureLevelParameter(framebuffer.colorTextureID, GL_TEXTURE_WIDTH), 4);
  EXPECT_EQ(textureLevelParameter(framebuffer.colorTextureID, GL_TEXTURE_HEIGHT), 4);
};



// =============================
// ======= BlitToScreen ========
// =============================
TEST(FramebufferBlitToScreen, ProducesNoGLError) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.bind();
  glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  framebuffer.unbind();

  while(glGetError() != GL_NO_ERROR);

  framebuffer.blitToScreen(128, 64);

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(FramebufferBlitToScreen, LeavesFramebuffersUnbound) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(64, 32);

  framebuffer.blitToScreen(128, 64);

  GLint read = -1;
  GLint draw = -1;

  glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read);
  glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);

  EXPECT_EQ(read, 0);
  EXPECT_EQ(draw, 0);
};

TEST(FramebufferBlitToScreen, DoesNotModifySourceTexture) {
  ViewportGuard guard;
  CW::Renderer::Framebuffer framebuffer(8, 8);

  framebuffer.bind();
  glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  framebuffer.unbind();

  framebuffer.blitToScreen(16, 16);

  std::vector<unsigned char> pixels(8 * 8 * 4);

  glBindTexture(GL_TEXTURE_2D, framebuffer.colorTextureID);
  glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
  glBindTexture(GL_TEXTURE_2D, 0);

  for(size_t i = 0; i < pixels.size(); i += 4) {
    ASSERT_EQ(pixels[i + 0], 0);
    ASSERT_EQ(pixels[i + 1], 0);
    ASSERT_EQ(pixels[i + 2], 255);
    ASSERT_EQ(pixels[i + 3], 255);
  };
};
