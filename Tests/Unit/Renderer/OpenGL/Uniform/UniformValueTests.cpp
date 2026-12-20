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

#include "CWindow/Renderer/OpenGL/Uniform/Uniform.h" 

#undef private
#undef protected



// the GL context comes from the shared global `renderer` defined in RendererContext.cpp

namespace {

const std::string uniform_vertex_source = R"(
#version 430 core
uniform int u_int;
uniform ivec2 u_ivec2;
uniform ivec3 u_ivec3;
uniform ivec4 u_ivec4;
uniform float u_float;
uniform vec2 u_vec2;
uniform vec3 u_vec3;
uniform vec4 u_vec4;
uniform double u_double;
uniform dvec2 u_dvec2;
uniform dvec3 u_dvec3;
uniform dvec4 u_dvec4;
uniform mat2 u_mat2;
uniform mat3 u_mat3;
uniform mat4 u_mat4;
void main() {
  float s = float(u_int) + float(u_ivec2.x) + float(u_ivec3.x) + float(u_ivec4.x)
          + u_float + u_vec2.x + u_vec3.x + u_vec4.x
          + float(u_double) + float(u_dvec2.x) + float(u_dvec3.x) + float(u_dvec4.x)
          + u_mat2[0][0] + u_mat3[0][0] + u_mat4[0][0];
  gl_Position = vec4(s);
}
)";

const std::string uniform_fragment_source = R"(
#version 430 core
out vec4 color;
void main() {
  color = vec4(1.0);
}
)";

GLuint compileStage(GLenum type, const std::string& source) {
  GLuint shader = glCreateShader(type);
  const char* data = source.c_str();
  glShaderSource(shader, 1, &data, nullptr);
  glCompileShader(shader);
  return shader;
};

// links a program that declares and uses every supported uniform type and makes it current,
// because Uniform::bind() writes to the program that is currently in use
struct UniformProgram {
  GLuint program = 0;
  bool linked = false;

  UniformProgram() {
    GLuint vertex = compileStage(GL_VERTEX_SHADER, uniform_vertex_source);
    GLuint fragment = compileStage(GL_FRAGMENT_SHADER, uniform_fragment_source);

    program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint status = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    linked = status == GL_TRUE;

    glUseProgram(program);
  };

  ~UniformProgram() {
    glUseProgram(0);
    glDeleteProgram(program);
  };
};

template<typename T>
CW::Renderer::Shared::UniformData createUniformData(const std::string& name, const T& value) {
  CW::Renderer::Shared::UniformData data;
  data[name].set(value);
  return data;
};

void bindData(UniformProgram& fixture, const CW::Renderer::Shared::UniformData& data) {
  CW::Renderer::Uniform uniform;
  uniform.setUniformData(data);

  GLuint program = fixture.program;
  uniform.bind(program);
};

std::vector<GLint> readInts(GLuint program, const char* name, size_t count) {
  std::vector<GLint> result(count, -1);
  glGetUniformiv(program, glGetUniformLocation(program, name), result.data());
  return result;
};

std::vector<float> readFloats(GLuint program, const char* name, size_t count) {
  std::vector<float> result(count, -1.0f);
  glGetUniformfv(program, glGetUniformLocation(program, name), result.data());
  return result;
};

std::vector<double> readDoubles(GLuint program, const char* name, size_t count) {
  std::vector<double> result(count, -1.0);
  glGetUniformdv(program, glGetUniformLocation(program, name), result.data());
  return result;
};

template<typename Element, typename T>
std::vector<Element> componentsOf(const T& value) {
  const Element* first = reinterpret_cast<const Element*>(glm::value_ptr(value));
  return std::vector<Element>(first, first + sizeof(T) / sizeof(Element));
};

};



// =============================
// ====== Generic behavior =====
// =============================
TEST(UniformBindValues, FixtureProgramLinks) {
  UniformProgram fixture;

  EXPECT_TRUE(fixture.linked);
};

TEST(UniformBindValues, ProducesNoGLErrorForAllSupportedTypes) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  CW::Renderer::Shared::UniformData data;
  data["u_int"].set(1);
  data["u_ivec2"].set(glm::ivec2(1, 2));
  data["u_ivec3"].set(glm::ivec3(1, 2, 3));
  data["u_ivec4"].set(glm::ivec4(1, 2, 3, 4));
  data["u_float"].set(1.5f);
  data["u_vec2"].set(glm::vec2(1.0f));
  data["u_vec3"].set(glm::vec3(1.0f));
  data["u_vec4"].set(glm::vec4(1.0f));
  data["u_double"].set(1.5);
  data["u_dvec2"].set(glm::dvec2(1.0));
  data["u_dvec3"].set(glm::dvec3(1.0));
  data["u_dvec4"].set(glm::dvec4(1.0));
  data["u_mat2"].set(glm::mat2(1.0f));
  data["u_mat3"].set(glm::mat3(1.0f));
  data["u_mat4"].set(glm::mat4(1.0f));

  while(glGetError() != GL_NO_ERROR);

  bindData(fixture, data);

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(UniformBindValues, SetsMultipleUniformsAtOnce) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  CW::Renderer::Shared::UniformData data;
  data["u_int"].set(7);
  data["u_float"].set(1.5f);
  data["u_vec3"].set(glm::vec3(1.0f, 2.0f, 3.0f));

  bindData(fixture, data);

  EXPECT_EQ(readInts(fixture.program, "u_int", 1), (std::vector<GLint>{7}));
  EXPECT_EQ(readFloats(fixture.program, "u_float", 1), (std::vector<float>{1.5f}));
  EXPECT_EQ(readFloats(fixture.program, "u_vec3", 3), (std::vector<float>{1.0f, 2.0f, 3.0f}));
};

TEST(UniformBindValues, OverwritesPreviousValue) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  CW::Renderer::Uniform uniform;
  GLuint program = fixture.program;

  uniform.setUniformData(createUniformData("u_float", 1.5f));
  uniform.bind(program);

  uniform.setUniformData(createUniformData("u_float", 9.0f));
  uniform.bind(program);

  EXPECT_EQ(readFloats(program, "u_float", 1), (std::vector<float>{9.0f}));
};

TEST(UniformBindValues, UnsetUniformsKeepTheirValue) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  bindData(fixture, createUniformData("u_float", 1.5f));

  EXPECT_EQ(readInts(fixture.program, "u_int", 1), (std::vector<GLint>{0}));
};

TEST(UniformBindValues, UnknownNameIsIgnored) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  while(glGetError() != GL_NO_ERROR);

  EXPECT_NO_THROW(bindData(fixture, createUniformData("does_not_exist", 1.5f)));
  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(UniformBindValues, ExplicitSizeOfOneBehavesLikeDefault) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  CW::Renderer::Shared::UniformData data;
  data["u_float"].set(2.5f, 1);

  bindData(fixture, data);

  EXPECT_EQ(readFloats(fixture.program, "u_float", 1), (std::vector<float>{2.5f}));
};



// =============================
// ============ int ============
// =============================
TEST(UniformBindValues, UploadsInt) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  bindData(fixture, createUniformData("u_int", 42));

  EXPECT_EQ(readInts(fixture.program, "u_int", 1), (std::vector<GLint>{42}));
};

TEST(UniformBindValues, UploadsNegativeInt) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  bindData(fixture, createUniformData("u_int", -7));

  EXPECT_EQ(readInts(fixture.program, "u_int", 1), (std::vector<GLint>{-7}));
};

TEST(UniformBindValues, UploadsIvec2) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::ivec2 value(1, 2);
  bindData(fixture, createUniformData("u_ivec2", value));

  EXPECT_EQ(readInts(fixture.program, "u_ivec2", 2), componentsOf<GLint>(value));
};

TEST(UniformBindValues, UploadsIvec3) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::ivec3 value(1, 2, 3);
  bindData(fixture, createUniformData("u_ivec3", value));

  EXPECT_EQ(readInts(fixture.program, "u_ivec3", 3), componentsOf<GLint>(value));
};

TEST(UniformBindValues, UploadsIvec4) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::ivec4 value(1, 2, 3, 4);
  bindData(fixture, createUniformData("u_ivec4", value));

  EXPECT_EQ(readInts(fixture.program, "u_ivec4", 4), componentsOf<GLint>(value));
};



// =============================
// =========== float ===========
// =============================
TEST(UniformBindValues, UploadsFloat) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  bindData(fixture, createUniformData("u_float", 1.5f));

  EXPECT_EQ(readFloats(fixture.program, "u_float", 1), (std::vector<float>{1.5f}));
};

TEST(UniformBindValues, UploadsVec2) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::vec2 value(1.5f, 2.5f);
  bindData(fixture, createUniformData("u_vec2", value));

  EXPECT_EQ(readFloats(fixture.program, "u_vec2", 2), componentsOf<float>(value));
};

TEST(UniformBindValues, UploadsVec3) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::vec3 value(1.5f, 2.5f, 3.5f);
  bindData(fixture, createUniformData("u_vec3", value));

  EXPECT_EQ(readFloats(fixture.program, "u_vec3", 3), componentsOf<float>(value));
};

TEST(UniformBindValues, UploadsVec4) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::vec4 value(1.5f, 2.5f, 3.5f, 4.5f);
  bindData(fixture, createUniformData("u_vec4", value));

  EXPECT_EQ(readFloats(fixture.program, "u_vec4", 4), componentsOf<float>(value));
};



// =============================
// =========== double ==========
// =============================
TEST(UniformBindValues, UploadsDouble) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  bindData(fixture, createUniformData("u_double", 1.25));

  EXPECT_EQ(readDoubles(fixture.program, "u_double", 1), (std::vector<double>{1.25}));
};

TEST(UniformBindValues, UploadsDvec2) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::dvec2 value(1.25, 2.25);
  bindData(fixture, createUniformData("u_dvec2", value));

  EXPECT_EQ(readDoubles(fixture.program, "u_dvec2", 2), componentsOf<double>(value));
};

TEST(UniformBindValues, UploadsDvec3) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::dvec3 value(1.25, 2.25, 3.25);
  bindData(fixture, createUniformData("u_dvec3", value));

  EXPECT_EQ(readDoubles(fixture.program, "u_dvec3", 3), componentsOf<double>(value));
};

TEST(UniformBindValues, UploadsDvec4) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::dvec4 value(1.25, 2.25, 3.25, 4.25);
  bindData(fixture, createUniformData("u_dvec4", value));

  EXPECT_EQ(readDoubles(fixture.program, "u_dvec4", 4), componentsOf<double>(value));
};



// =============================
// ========== matrices =========
// =============================
TEST(UniformBindValues, UploadsMat2) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::mat2 value(1.0f, 2.0f, 3.0f, 4.0f);
  bindData(fixture, createUniformData("u_mat2", value));

  EXPECT_EQ(readFloats(fixture.program, "u_mat2", 4), componentsOf<float>(value));
};

TEST(UniformBindValues, UploadsMat3) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  const glm::mat3 value(1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f);
  bindData(fixture, createUniformData("u_mat3", value));

  EXPECT_EQ(readFloats(fixture.program, "u_mat3", 9), componentsOf<float>(value));
};

TEST(UniformBindValues, UploadsMat4) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  glm::mat4 value(1.0f);
  for(int column = 0; column < 4; column++)
    for(int row = 0; row < 4; row++)
      value[column][row] = static_cast<float>(column * 4 + row + 1);

  bindData(fixture, createUniformData("u_mat4", value));

  EXPECT_EQ(readFloats(fixture.program, "u_mat4", 16), componentsOf<float>(value));
};

TEST(UniformBindValues, MatrixColumnsAreNotTransposed) {
  UniformProgram fixture;
  ASSERT_TRUE(fixture.linked);

  glm::mat4 value(1.0f);
  value[3] = glm::vec4(10.0f, 20.0f, 30.0f, 1.0f);

  bindData(fixture, createUniformData("u_mat4", value));

  const std::vector<float> gpu = readFloats(fixture.program, "u_mat4", 16);

  EXPECT_EQ(gpu[12], 10.0f);
  EXPECT_EQ(gpu[13], 20.0f);
  EXPECT_EQ(gpu[14], 30.0f);
};
