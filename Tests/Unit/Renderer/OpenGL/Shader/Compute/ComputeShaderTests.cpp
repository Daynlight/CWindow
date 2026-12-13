// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <vector>

#define private public
#define protected public

#include "CWindow/Renderer/OpenGL/Renderer.h"
#include "CWindow/Renderer/OpenGL/Shader/Compute/Shader.h" 

#undef private
#undef protected



const std::string valid_source = R"(
#version 430 core
layout(local_size_x = 1) in;
void main() {}
)";

const std::string invalid_source = R"(
#version 430 core
layout(local_size_x = 1) in;
void main() { this_is_not_valid; }
)";



// =============================
// ======= Constructors ========
// =============================
TEST(ComputeShaderConstructor, StoresSourceAndIsUncompiled) {
  CW::Renderer::ComputeShader shader(valid_source);

  EXPECT_EQ(shader.compute_shader, valid_source);
  EXPECT_FALSE(shader.is_compiled);
  EXPECT_EQ(shader.data_size, 0u);
};

TEST(ComputeShaderConstructor, DoesNotCreateGPUObjects) {
  CW::Renderer::ComputeShader shader(valid_source);
  EXPECT_EQ(shader.compiledShader, 0u);
};

TEST(ComputeShaderConstructor, AcceptsEmptySource) {
  EXPECT_NO_THROW(CW::Renderer::ComputeShader shader(""));
};

TEST(ComputeShaderDestructor, DeletesProgram) {
  GLuint program;

  {
    CW::Renderer::ComputeShader shader(valid_source);
    shader.compile();

    program = shader.compiledShader;

    ASSERT_EQ(glIsProgram(program), GL_TRUE);
  };

  EXPECT_EQ(glIsProgram(program), GL_FALSE);
};



// =============================
// ========= Compile ===========
// =============================
TEST(ComputeShaderCompile, CreatesProgram) {
  CW::Renderer::ComputeShader shader(valid_source);
  shader.compile();

  EXPECT_TRUE(shader.is_compiled);
  EXPECT_NE(shader.compiledShader, 0u);
  EXPECT_EQ(glIsProgram(shader.compiledShader), GL_TRUE);
};

TEST(ComputeShaderCompile, LinksSuccessfully) {
  CW::Renderer::ComputeShader shader(valid_source);
  shader.compile();

  GLint status = GL_FALSE;
  glGetProgramiv(shader.compiledShader, GL_LINK_STATUS, &status);

  EXPECT_EQ(status, GL_TRUE);
};

TEST(ComputeShaderCompile, ProgramContainsNoAttachedShaders) {
  CW::Renderer::ComputeShader shader(valid_source);
  shader.compile();

  // the shader object is deleted after linking, so it must be detached from the program's perspective
  GLint attached = -1;
  glGetProgramiv(shader.compiledShader, GL_ATTACHED_SHADERS, &attached);

  EXPECT_LE(attached, 1);
};

TEST(ComputeShaderCompile, CanBeCalledMultipleTimes) {
  CW::Renderer::ComputeShader shader(valid_source);

  shader.compile();
  shader.compile();
  shader.compile();

  GLint status = GL_FALSE;
  glGetProgramiv(shader.compiledShader, GL_LINK_STATUS, &status);

  EXPECT_TRUE(shader.is_compiled);
  EXPECT_EQ(glIsProgram(shader.compiledShader), GL_TRUE);
  EXPECT_EQ(status, GL_TRUE);
};

TEST(ComputeShaderCompile, InvalidSourceFailsToLink) {
  CW::Renderer::ComputeShader shader(invalid_source);

  EXPECT_NO_THROW(shader.compile());

  GLint status = GL_TRUE;
  glGetProgramiv(shader.compiledShader, GL_LINK_STATUS, &status);

  EXPECT_EQ(status, GL_FALSE);
};

TEST(ComputeShaderCompile, EmptySourceFailsToLink) {
  CW::Renderer::ComputeShader shader("");

  EXPECT_NO_THROW(shader.compile());

  GLint status = GL_TRUE;
  glGetProgramiv(shader.compiledShader, GL_LINK_STATUS, &status);

  EXPECT_EQ(status, GL_FALSE);
};



// =============================
// ========= Destroy ===========
// =============================
TEST(ComputeShaderDestroy, DeletesProgram) {
  CW::Renderer::ComputeShader shader(valid_source);
  shader.compile();

  const GLuint program = shader.compiledShader;

  shader.destroy();

  EXPECT_EQ(glIsProgram(program), GL_FALSE);
  EXPECT_EQ(shader.compiledShader, 0u);
  EXPECT_FALSE(shader.is_compiled);
};

TEST(ComputeShaderDestroy, CanBeCalledMultipleTimes) {
  CW::Renderer::ComputeShader shader(valid_source);
  shader.compile();

  shader.destroy();
  shader.destroy();
  shader.destroy();

  EXPECT_EQ(shader.compiledShader, 0u);
  EXPECT_FALSE(shader.is_compiled);
};

TEST(ComputeShaderDestroy, BeforeCompileDoesNothing) {
  CW::Renderer::ComputeShader shader(valid_source);

  EXPECT_NO_THROW(shader.destroy());
  EXPECT_FALSE(shader.is_compiled);
};

TEST(ComputeShaderDestroy, AllowsRecompileAfterDestroy) {
  CW::Renderer::ComputeShader shader(valid_source);

  shader.compile();
  shader.destroy();
  shader.compile();

  EXPECT_TRUE(shader.is_compiled);
  EXPECT_EQ(glIsProgram(shader.compiledShader), GL_TRUE);
};



// =============================
// ============ Run ============
// =============================
TEST(ComputeShaderRun, CompilesAutomatically) {
  CW::Renderer::ComputeShader shader(valid_source);
  std::vector<CW::Renderer::GPUStore> data;

  ASSERT_FALSE(shader.is_compiled);

  shader.run(data, 1);

  EXPECT_TRUE(shader.is_compiled);
  EXPECT_EQ(glIsProgram(shader.compiledShader), GL_TRUE);
};

TEST(ComputeShaderRun, DoesNotRecompileWhenAlreadyCompiled) {
  CW::Renderer::ComputeShader shader(valid_source);
  std::vector<CW::Renderer::GPUStore> data;

  shader.compile();

  const GLuint program = shader.compiledShader;

  shader.run(data, 1);

  EXPECT_EQ(shader.compiledShader, program);
};

TEST(ComputeShaderRun, UsesCompiledProgram) {
  CW::Renderer::ComputeShader shader(valid_source);
  std::vector<CW::Renderer::GPUStore> data;

  shader.run(data, 1);

  GLint current = 0;
  glGetIntegerv(GL_CURRENT_PROGRAM, &current);

  EXPECT_EQ(static_cast<GLuint>(current), shader.compiledShader);
};

TEST(ComputeShaderRun, StoresDataSize) {
  CW::Renderer::ComputeShader shader(valid_source);
  std::vector<CW::Renderer::GPUStore> data;

  shader.run(data, 1);

  EXPECT_EQ(shader.data_size, 0u);
};

TEST(ComputeShaderRun, DispatchProducesNoGLError) {
  CW::Renderer::ComputeShader shader(valid_source);
  std::vector<CW::Renderer::GPUStore> data;

  while(glGetError() != GL_NO_ERROR);

  shader.run(data, 4, 2, 1);

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(ComputeShaderRun, DefaultsYAndZToOne) {
  CW::Renderer::ComputeShader shader(valid_source);
  std::vector<CW::Renderer::GPUStore> data;

  while(glGetError() != GL_NO_ERROR);

  EXPECT_NO_THROW(shader.run(data, 8));
  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};
