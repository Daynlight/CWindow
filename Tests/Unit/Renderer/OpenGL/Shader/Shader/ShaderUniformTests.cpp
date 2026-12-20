// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>

#define private public
#define protected public

#include "CWindow/Renderer/OpenGL/Shader/Shader/Shader.h"
#include "CWindow/Renderer/OpenGL/Uniform/Uniform.h"     

#undef private
#undef protected



// the GL context comes from the shared global `renderer` defined in RendererContext.cpp

namespace {

const std::string vertex_source = R"(
#version 430 core
uniform float u_scale;
uniform vec3 u_offset;
layout(location = 0) in vec3 position;
void main() {
  gl_Position = vec4(position * u_scale + u_offset, 1.0);
}
)";

const std::string fragment_source = R"(
#version 430 core
out vec4 color;
void main() {
  color = vec4(1.0);
}
)";

float readFloat(GLuint program, const char* name) {
  float value = -1.0f;
  glGetUniformfv(program, glGetUniformLocation(program, name), &value);
  return value;
};

};



TEST(ShaderBindUniforms, BindAppliesUniformValues) {
  CW::Renderer::Shader shader(vertex_source, fragment_source);

  CW::Renderer::Shared::UniformData data;
  data["u_scale"].set(2.5f);

  CW::Renderer::Uniform uniform;
  uniform.setUniformData(data);
  shader.getUniforms().push_back(&uniform);

  shader.bind();

  EXPECT_EQ(readFloat(shader.getShaderProgram(), "u_scale"), 2.5f);

  shader.unbind();
};

TEST(ShaderBindUniforms, BindAppliesEveryUniformInTheList) {
  CW::Renderer::Shader shader(vertex_source, fragment_source);

  CW::Renderer::Shared::UniformData first_data;
  first_data["u_scale"].set(2.5f);

  CW::Renderer::Shared::UniformData second_data;
  second_data["u_offset"].set(glm::vec3(1.0f, 2.0f, 3.0f));

  CW::Renderer::Uniform first;
  CW::Renderer::Uniform second;
  first.setUniformData(first_data);
  second.setUniformData(second_data);

  shader.getUniforms().push_back(&first);
  shader.getUniforms().push_back(&second);

  shader.bind();

  float offset[3] = {0.0f, 0.0f, 0.0f};
  glGetUniformfv(shader.getShaderProgram(), glGetUniformLocation(shader.getShaderProgram(), "u_offset"), offset);

  EXPECT_EQ(readFloat(shader.getShaderProgram(), "u_scale"), 2.5f);
  EXPECT_EQ(offset[0], 1.0f);
  EXPECT_EQ(offset[1], 2.0f);
  EXPECT_EQ(offset[2], 3.0f);

  shader.unbind();
};

TEST(ShaderBindUniforms, BindCreatesUniformBuffers) {
  CW::Renderer::Shader shader(vertex_source, fragment_source);

  CW::Renderer::Uniform uniform;
  shader.getUniforms().push_back(&uniform);

  ASSERT_EQ(uniform.UBO, 0u);

  shader.bind();

  EXPECT_NE(uniform.UBO, 0u);

  shader.unbind();
};

TEST(ShaderBindUniforms, ChangedUniformDataIsAppliedOnNextBind) {
  CW::Renderer::Shader shader(vertex_source, fragment_source);

  CW::Renderer::Shared::UniformData data;
  data["u_scale"].set(1.0f);

  CW::Renderer::Uniform uniform;
  uniform.setUniformData(data);
  shader.getUniforms().push_back(&uniform);

  shader.bind();

  data["u_scale"].set(4.0f);
  uniform.setUniformData(data);

  shader.bind();

  EXPECT_EQ(readFloat(shader.getShaderProgram(), "u_scale"), 4.0f);

  shader.unbind();
};

TEST(ShaderBindUniforms, RecompiledShaderGetsUniformsAgain) {
  CW::Renderer::Shader shader(vertex_source, fragment_source);

  CW::Renderer::Shared::UniformData data;
  data["u_scale"].set(2.5f);

  CW::Renderer::Uniform uniform;
  uniform.setUniformData(data);
  shader.getUniforms().push_back(&uniform);

  shader.bind();
  shader.setFragmentShader(fragment_source);
  shader.bind();

  EXPECT_EQ(readFloat(shader.getShaderProgram(), "u_scale"), 2.5f);

  shader.unbind();
};

TEST(ShaderBindUniforms, BindWithoutUniformsProducesNoGLError) {
  CW::Renderer::Shader shader(vertex_source, fragment_source);

  while(glGetError() != GL_NO_ERROR);

  shader.bind();

  EXPECT_EQ(glGetError(), GL_NO_ERROR);

  shader.unbind();
};

TEST(ShaderBindUniforms, CopiedShaderSharesUniformPointers) {
  CW::Renderer::Shader source(vertex_source, fragment_source);

  CW::Renderer::Uniform uniform;
  source.getUniforms().push_back(&uniform);

  CW::Renderer::Shader copy(source);

  // documents the current behavior: uniforms are non-owning pointers and are copied as such
  ASSERT_EQ(copy.getUniforms().size(), 1u);
  EXPECT_EQ(copy.getUniforms()[0], &uniform);
};
