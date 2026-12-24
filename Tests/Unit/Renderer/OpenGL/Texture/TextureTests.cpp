// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <vector>
#include <cstring>
#include <type_traits>

#define private public
#define protected public

#include "CWindow/Renderer/OpenGL/Texture/Texture.h" 

#undef private
#undef protected



namespace {

constexpr int texture_width = 4;
constexpr int texture_height = 4;
constexpr size_t texture_bytes = texture_width * texture_height * 4;

CW::Renderer::TextureData createTextureData() {
  static unsigned char pixels[texture_bytes];

  for(size_t i = 0; i < texture_bytes; i++)
    pixels[i] = static_cast<unsigned char>(i * 3 + 1);

  CW::Renderer::TextureData data;
  data.width = texture_width;
  data.height = texture_height;
  data.format = GL_RGBA;
  data.data = pixels;

  return data;
};

GLint boundTexture() {
  GLint current = -1;
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &current);
  return current;
};

GLint textureParameter(GLuint texture, GLenum parameter) {
  GLint value = -1;

  glBindTexture(GL_TEXTURE_2D, texture);
  glGetTexParameteriv(GL_TEXTURE_2D, parameter, &value);
  glBindTexture(GL_TEXTURE_2D, 0);

  return value;
};

GLint textureLevelParameter(GLuint texture, GLint level, GLenum parameter) {
  GLint value = -1;

  glBindTexture(GL_TEXTURE_2D, texture);
  glGetTexLevelParameteriv(GL_TEXTURE_2D, level, parameter, &value);
  glBindTexture(GL_TEXTURE_2D, 0);

  return value;
};

};



// =============================
// ======= Constructors ========
// =============================
TEST(TextureDefaultConstructor, InitializesAsUncompiled) {
  CW::Renderer::Texture texture;

  EXPECT_EQ(texture.texture, 0u);
  EXPECT_FALSE(texture.is_compiled);
  EXPECT_EQ(texture.min_filter, GL_LINEAR);
  EXPECT_EQ(texture.max_filter, GL_LINEAR);
};

TEST(TextureConstructor, CompilesImmediately) {
  CW::Renderer::Texture texture(createTextureData());

  EXPECT_TRUE(texture.is_compiled);
  EXPECT_NE(texture.texture, 0u);
  EXPECT_EQ(glIsTexture(texture.texture), GL_TRUE);
};

TEST(TextureConstructor, StoresFilters) {
  CW::Renderer::Texture texture(createTextureData(), GL_NEAREST, GL_LINEAR);

  EXPECT_EQ(texture.min_filter, GL_NEAREST);
  EXPECT_EQ(texture.max_filter, GL_LINEAR);
};

TEST(TextureTraits, MoveIsNoexcept) {
  EXPECT_TRUE(std::is_nothrow_move_constructible<CW::Renderer::Texture>::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<CW::Renderer::Texture>::value);
};

TEST(TextureDestructor, DeletesGPUObject) {
  GLuint id;

  {
    CW::Renderer::Texture texture(createTextureData());
    id = texture.texture;

    ASSERT_EQ(glIsTexture(id), GL_TRUE);
  };

  EXPECT_EQ(glIsTexture(id), GL_FALSE);
};

TEST(TextureDestructor, UncompiledTextureDoesNotTouchGL) {
  while(glGetError() != GL_NO_ERROR);

  {
    CW::Renderer::Texture texture;
  };

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

// copy
TEST(TextureCopyConstructor, CopiesCPUState) {
  CW::Renderer::Texture source(createTextureData(), GL_NEAREST, GL_NEAREST);

  CW::Renderer::Texture copy(source);

  EXPECT_EQ(copy.data.width, source.data.width);
  EXPECT_EQ(copy.data.height, source.data.height);
  EXPECT_EQ(copy.data.format, source.data.format);
  EXPECT_EQ(copy.min_filter, GL_NEAREST);
  EXPECT_EQ(copy.max_filter, GL_NEAREST);
};

TEST(TextureCopyConstructor, DoesNotShareGPUObjects) {
  CW::Renderer::Texture source(createTextureData());

  CW::Renderer::Texture copy(source);

  EXPECT_FALSE(copy.is_compiled);
  EXPECT_EQ(copy.texture, 0u);
};

TEST(TextureCopyConstructor, DestroyingCopyDoesNotDeleteSourceTexture) {
  CW::Renderer::Texture source(createTextureData());

  const GLuint id = source.texture;

  {
    CW::Renderer::Texture copy(source);
  };

  EXPECT_EQ(glIsTexture(id), GL_TRUE);
};

TEST(TextureCopyConstructor, CreatesIndependentTextureAfterCompile) {
  CW::Renderer::Texture source(createTextureData());

  CW::Renderer::Texture copy(source);
  copy.compile();

  EXPECT_NE(copy.texture, source.texture);
  EXPECT_EQ(glIsTexture(source.texture), GL_TRUE);
  EXPECT_EQ(glIsTexture(copy.texture), GL_TRUE);
};

TEST(TextureCopyAssignment, DestroysPreviousGPUObjects) {
  CW::Renderer::Texture source(createTextureData());
  CW::Renderer::Texture target(createTextureData());

  const GLuint old_texture = target.texture;

  target = source;

  EXPECT_EQ(glIsTexture(old_texture), GL_FALSE);
  EXPECT_FALSE(target.is_compiled);
  EXPECT_EQ(target.texture, 0u);
};

TEST(TextureCopyAssignment, CopiesCPUState) {
  CW::Renderer::Texture source(createTextureData(), GL_NEAREST, GL_NEAREST);
  CW::Renderer::Texture target;

  target = source;

  EXPECT_EQ(target.data.width, source.data.width);
  EXPECT_EQ(target.data.height, source.data.height);
  EXPECT_EQ(target.min_filter, GL_NEAREST);
  EXPECT_EQ(target.max_filter, GL_NEAREST);
};

TEST(TextureCopyAssignment, DoesNotShareGPUObjects) {
  CW::Renderer::Texture source(createTextureData());
  CW::Renderer::Texture target;

  const GLuint id = source.texture;

  target = source;
  target.destroy();

  EXPECT_EQ(glIsTexture(id), GL_TRUE);
};

TEST(TextureCopyAssignment, SelfAssignmentKeepsState) {
  CW::Renderer::Texture texture(createTextureData());

  const GLuint id = texture.texture;

  CW::Renderer::Texture& alias = texture;
  texture = alias;

  EXPECT_TRUE(texture.is_compiled);
  EXPECT_EQ(texture.texture, id);
  EXPECT_EQ(glIsTexture(id), GL_TRUE);
};

// move
TEST(TextureMoveConstructor, TransfersGPUObject) {
  CW::Renderer::Texture source(createTextureData(), GL_NEAREST, GL_NEAREST);

  const GLuint id = source.texture;

  CW::Renderer::Texture moved(std::move(source));

  EXPECT_EQ(moved.texture, id);
  EXPECT_TRUE(moved.is_compiled);
  EXPECT_EQ(moved.min_filter, GL_NEAREST);
  EXPECT_EQ(moved.max_filter, GL_NEAREST);

  EXPECT_EQ(source.texture, 0u);
  EXPECT_FALSE(source.is_compiled);
  EXPECT_EQ(source.min_filter, GL_LINEAR);
  EXPECT_EQ(source.max_filter, GL_LINEAR);

  EXPECT_EQ(glIsTexture(id), GL_TRUE);
};

TEST(TextureMoveConstructor, DestroyingMovedFromDoesNotDeleteTexture) {
  GLuint id;
  CW::Renderer::Texture moved;

  {
    CW::Renderer::Texture source(createTextureData());
    id = source.texture;

    moved = std::move(source);
  };

  EXPECT_EQ(glIsTexture(id), GL_TRUE);
};

TEST(TextureMoveAssignment, DeletesTargetAndTransfersSourceTexture) {
  CW::Renderer::Texture source(createTextureData());
  CW::Renderer::Texture target(createTextureData());

  const GLuint source_id = source.texture;
  const GLuint target_id = target.texture;

  target = std::move(source);

  EXPECT_EQ(glIsTexture(target_id), GL_FALSE);

  EXPECT_EQ(target.texture, source_id);
  EXPECT_TRUE(target.is_compiled);
  EXPECT_EQ(glIsTexture(source_id), GL_TRUE);

  EXPECT_EQ(source.texture, 0u);
  EXPECT_FALSE(source.is_compiled);
};

TEST(TextureMoveAssignment, SelfAssignmentKeepsTexture) {
  CW::Renderer::Texture texture(createTextureData());

  const GLuint id = texture.texture;

  CW::Renderer::Texture& alias = texture;
  texture = std::move(alias);

  EXPECT_TRUE(texture.is_compiled);
  EXPECT_EQ(texture.texture, id);
  EXPECT_EQ(glIsTexture(id), GL_TRUE);
};



// =============================
// ========= Compile ===========
// =============================
TEST(TextureCompile, CreatesGPUObject) {
  CW::Renderer::Texture texture;
  texture.data = createTextureData();

  texture.compile();

  EXPECT_TRUE(texture.is_compiled);
  EXPECT_NE(texture.texture, 0u);
  EXPECT_EQ(glIsTexture(texture.texture), GL_TRUE);
};

TEST(TextureCompile, UploadsCorrectSize) {
  CW::Renderer::Texture texture(createTextureData());

  EXPECT_EQ(textureLevelParameter(texture.texture, 0, GL_TEXTURE_WIDTH), texture_width);
  EXPECT_EQ(textureLevelParameter(texture.texture, 0, GL_TEXTURE_HEIGHT), texture_height);
};

TEST(TextureCompile, UploadsExactPixels) {
  CW::Renderer::TextureData data = createTextureData();
  CW::Renderer::Texture texture(data);

  std::vector<unsigned char> gpu_pixels(texture_bytes);

  glBindTexture(GL_TEXTURE_2D, texture.texture);
  glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, gpu_pixels.data());
  glBindTexture(GL_TEXTURE_2D, 0);

  EXPECT_EQ(std::memcmp(gpu_pixels.data(), data.data, texture_bytes), 0);
};

TEST(TextureCompile, GeneratesMipmaps) {
  CW::Renderer::Texture texture(createTextureData());

  // 4x4 -> 2x2 -> 1x1
  EXPECT_EQ(textureLevelParameter(texture.texture, 1, GL_TEXTURE_WIDTH), texture_width / 2);
  EXPECT_EQ(textureLevelParameter(texture.texture, 2, GL_TEXTURE_WIDTH), 1);
};

TEST(TextureCompile, AppliesFilters) {
  CW::Renderer::Texture texture(createTextureData(), GL_NEAREST, GL_LINEAR);

  EXPECT_EQ(textureParameter(texture.texture, GL_TEXTURE_MIN_FILTER), GL_NEAREST);
  EXPECT_EQ(textureParameter(texture.texture, GL_TEXTURE_MAG_FILTER), GL_LINEAR);
};

TEST(TextureCompile, UsesRepeatWrapping) {
  CW::Renderer::Texture texture(createTextureData());

  EXPECT_EQ(textureParameter(texture.texture, GL_TEXTURE_WRAP_S), GL_REPEAT);
  EXPECT_EQ(textureParameter(texture.texture, GL_TEXTURE_WRAP_T), GL_REPEAT);
};

TEST(TextureCompile, WithDataStoresDataAndFilters) {
  CW::Renderer::Texture texture;

  texture.compile(createTextureData(), GL_NEAREST, GL_NEAREST);

  EXPECT_TRUE(texture.is_compiled);
  EXPECT_EQ(texture.data.width, texture_width);
  EXPECT_EQ(texture.min_filter, GL_NEAREST);
  EXPECT_EQ(texture.max_filter, GL_NEAREST);
  EXPECT_EQ(textureParameter(texture.texture, GL_TEXTURE_MIN_FILTER), GL_NEAREST);
};

TEST(TextureCompile, LeavesTextureUnbound) {
  CW::Renderer::Texture texture(createTextureData());

  EXPECT_EQ(boundTexture(), 0);
};

TEST(TextureCompile, ProducesNoGLError) {
  while(glGetError() != GL_NO_ERROR);

  CW::Renderer::Texture texture(createTextureData());

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(TextureCompile, RecompileDeletesPreviousTexture) {
  CW::Renderer::Texture texture(createTextureData());

  const GLuint old_texture = texture.texture;

  texture.compile();

  // the driver may reuse the freed name, so only check when it differs
  if(texture.texture != old_texture)
    EXPECT_EQ(glIsTexture(old_texture), GL_FALSE);

  EXPECT_TRUE(texture.is_compiled);
  EXPECT_EQ(glIsTexture(texture.texture), GL_TRUE);
};



// =============================
// ========= Destroy ===========
// =============================
TEST(TextureDestroy, DeletesTextureAndResetsState) {
  CW::Renderer::Texture texture(createTextureData());

  const GLuint id = texture.texture;

  texture.destroy();

  EXPECT_EQ(glIsTexture(id), GL_FALSE);
  EXPECT_EQ(texture.texture, 0u);
  EXPECT_FALSE(texture.is_compiled);
};

TEST(TextureDestroy, CanBeCalledMultipleTimes) {
  CW::Renderer::Texture texture(createTextureData());

  texture.destroy();
  texture.destroy();
  texture.destroy();

  EXPECT_EQ(texture.texture, 0u);
  EXPECT_FALSE(texture.is_compiled);
};

TEST(TextureDestroy, BeforeCompileDoesNothing) {
  CW::Renderer::Texture texture;

  EXPECT_NO_THROW(texture.destroy());
  EXPECT_FALSE(texture.is_compiled);
  EXPECT_EQ(texture.texture, 0u);
};

TEST(TextureDestroy, AllowsRecompileAfterDestroy) {
  CW::Renderer::Texture texture(createTextureData());

  texture.destroy();
  texture.compile();

  EXPECT_TRUE(texture.is_compiled);
  EXPECT_EQ(glIsTexture(texture.texture), GL_TRUE);
};



// =============================
// ======= Bind/Unbind =========
// =============================
TEST(TextureBind, BindsToTextureUnit) {
  CW::Renderer::Texture texture(createTextureData());

  texture.bind(0);

  EXPECT_EQ(static_cast<GLuint>(boundTexture()), texture.texture);

  texture.unbind();
};

TEST(TextureBind, BindsToRequestedSocket) {
  CW::Renderer::Texture texture(createTextureData());

  texture.bind(3);

  GLint active = 0;
  glGetIntegerv(GL_ACTIVE_TEXTURE, &active);

  EXPECT_EQ(active, GL_TEXTURE0 + 3);
  EXPECT_EQ(static_cast<GLuint>(boundTexture()), texture.texture);

  texture.unbind();

  glActiveTexture(GL_TEXTURE0);
};

TEST(TextureBind, UncompiledTextureBindsNothing) {
  CW::Renderer::Texture texture;

  texture.bind(0);

  EXPECT_EQ(boundTexture(), 0);
};

TEST(TextureBind, ProducesNoGLError) {
  CW::Renderer::Texture texture(createTextureData());

  while(glGetError() != GL_NO_ERROR);

  texture.bind(0);

  EXPECT_EQ(glGetError(), GL_NO_ERROR);

  texture.unbind();
};

TEST(TextureUnbind, ClearsBinding) {
  CW::Renderer::Texture texture(createTextureData());
  texture.bind(0);

  ASSERT_NE(boundTexture(), 0);

  texture.unbind();

  EXPECT_EQ(boundTexture(), 0);
};

TEST(TextureUnbind, WorksWithoutBind) {
  CW::Renderer::Texture texture;

  EXPECT_NO_THROW(texture.unbind());
  EXPECT_EQ(boundTexture(), 0);
};
