// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <vector>
#include <type_traits>

#define private public
#define protected public

#include "CWindow/Renderer/OpenGL/Shader/Shader/ShaderData.h"
#include "CWindow/Renderer/OpenGL/Shader/Shader/Shader.h"

#undef private
#undef protected



namespace {

const std::string vertex_source = R"(
#version 330 core
layout(location = 0) in vec3 position;
void main() {
  gl_Position = vec4(position, 1.0);
}
)";

const std::string fragment_source = R"(
#version 330 core
out vec4 color;
void main() {
  color = vec4(1.0);
}
)";

const std::string invalid_source = R"(
#version 330 core
void main() { this_is_not_valid; }
)";

GLint compileStatus(GLuint shader) {
  GLint status = GL_FALSE;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
  return status;
};

GLint linkStatus(GLuint program) {
  GLint status = GL_FALSE;
  glGetProgramiv(program, GL_LINK_STATUS, &status);
  return status;
};

std::vector<GLuint> attachedShaders(GLuint program) {
  GLint count = 0;
  glGetProgramiv(program, GL_ATTACHED_SHADERS, &count);

  std::vector<GLuint> shaders(static_cast<size_t>(count));
  GLsizei written = 0;
  glGetAttachedShaders(program, count, &written, shaders.data());
  shaders.resize(static_cast<size_t>(written));

  return shaders;
};

GLint currentProgram() {
  GLint current = -1;
  glGetIntegerv(GL_CURRENT_PROGRAM, &current);
  return current;
};

};



// =============================
// ===== ShaderData ctors ======
// =============================
TEST(ShaderDataDefaultConstructor, InitializesEmpty) {
  CW::Renderer::ShaderData data;

  EXPECT_EQ(data.source, "");
  EXPECT_EQ(data.type, 0u);
  EXPECT_EQ(data.shaderPart, 0u);
  EXPECT_FALSE(data.is_compiled);
};

TEST(ShaderDataConstructor, StoresSourceAndType) {
  CW::Renderer::ShaderData data(vertex_source, GL_VERTEX_SHADER);

  EXPECT_EQ(data.getSource(), vertex_source);
  EXPECT_EQ(data.type, static_cast<GLenum>(GL_VERTEX_SHADER));
  EXPECT_EQ(data.shaderPart, 0u);
  EXPECT_FALSE(data.is_compiled);
};

TEST(ShaderDataConstructor, DoesNotCreateGPUObjects) {
  CW::Renderer::ShaderData data(vertex_source, GL_VERTEX_SHADER);

  EXPECT_EQ(data.shaderPart, 0u);
  EXPECT_FALSE(data.is_compiled);
};

TEST(ShaderDataTraits, IsCopyable) {
  EXPECT_TRUE(std::is_copy_constructible<CW::Renderer::ShaderData>::value);
  EXPECT_TRUE(std::is_copy_assignable<CW::Renderer::ShaderData>::value);
};



// =============================
// === ShaderData compiling ====
// =============================
TEST(ShaderDataGetCompiledShader, ReturnsValidShaderObject) {
  CW::Renderer::ShaderData data(vertex_source, GL_VERTEX_SHADER);

  const GLuint shader = data.getCompiledShader();

  EXPECT_NE(shader, 0u);
  EXPECT_EQ(glIsShader(shader), GL_TRUE);

  glDeleteShader(shader);
};

TEST(ShaderDataGetCompiledShader, CreatesRequestedShaderType) {
  CW::Renderer::ShaderData vertex(vertex_source, GL_VERTEX_SHADER);
  CW::Renderer::ShaderData fragment(fragment_source, GL_FRAGMENT_SHADER);

  const GLuint vertex_shader = vertex.getCompiledShader();
  const GLuint fragment_shader = fragment.getCompiledShader();

  GLint vertex_type = 0;
  GLint fragment_type = 0;

  glGetShaderiv(vertex_shader, GL_SHADER_TYPE, &vertex_type);
  glGetShaderiv(fragment_shader, GL_SHADER_TYPE, &fragment_type);

  EXPECT_EQ(vertex_type, GL_VERTEX_SHADER);
  EXPECT_EQ(fragment_type, GL_FRAGMENT_SHADER);

  glDeleteShader(vertex_shader);
  glDeleteShader(fragment_shader);
};

TEST(ShaderDataGetCompiledShader, CompilesValidSource) {
  CW::Renderer::ShaderData data(vertex_source, GL_VERTEX_SHADER);

  const GLuint shader = data.getCompiledShader();

  EXPECT_EQ(compileStatus(shader), GL_TRUE);

  glDeleteShader(shader);
};

TEST(ShaderDataGetCompiledShader, InvalidSourceFailsToCompile) {
  CW::Renderer::ShaderData data(invalid_source, GL_VERTEX_SHADER);

  GLuint shader = 0;
  EXPECT_NO_THROW(shader = data.getCompiledShader());

  EXPECT_EQ(compileStatus(shader), GL_FALSE);

  glDeleteShader(shader);
};
