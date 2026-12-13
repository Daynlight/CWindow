// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <type_traits>

#define private public
#define protected public

#include "CWindow/Renderer/OpenGL/Uniform/Uniform.h"

#undef private
#undef protected




namespace {
CW::Renderer::Shared::UniformData createUniformData(const std::string& name) {
  CW::Renderer::Shared::UniformData data;
  data[name];
  return data;
};

const std::string empty_vertex_source = R"(
#version 430 core
void main() {
  gl_Position = vec4(0.0);
}
)";

const std::string empty_fragment_source = R"(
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

struct EmptyProgram {
  GLuint program = 0;
  bool linked = false;

  EmptyProgram() {
    GLuint vertex = compileStage(GL_VERTEX_SHADER, empty_vertex_source);
    GLuint fragment = compileStage(GL_FRAGMENT_SHADER, empty_fragment_source);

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

  ~EmptyProgram() {
    glUseProgram(0);
    glDeleteProgram(program);
  };
};

GLint boundUniformBuffer() {
  GLint current = -1;
  glGetIntegerv(GL_UNIFORM_BUFFER_BINDING, &current);
  return current;
};

};



// =============================
// ======= Constructors ========
// =============================
TEST(UniformDefaultConstructor, InitializesAsUncompiled) {
  CW::Renderer::Uniform uniform;

  // requires `GLuint UBO = 0;` in the header
  EXPECT_EQ(uniform.UBO, 0u);
  EXPECT_TRUE(uniform.uniform_data.getData().empty());
};

TEST(UniformTraits, MoveIsNoexcept) {
  EXPECT_TRUE(std::is_nothrow_move_constructible<CW::Renderer::Uniform>::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<CW::Renderer::Uniform>::value);
};

TEST(UniformDestructor, DeletesGPUObject) {
  GLuint ubo;

  {
    CW::Renderer::Uniform uniform;
    uniform.compile();

    ubo = uniform.UBO;

    ASSERT_EQ(glIsBuffer(ubo), GL_TRUE);
  };

  EXPECT_EQ(glIsBuffer(ubo), GL_FALSE);
};

TEST(UniformDestructor, UncompiledUniformDoesNotTouchGL) {
  while(glGetError() != GL_NO_ERROR);

  {
    CW::Renderer::Uniform uniform;
  };

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

// copy
TEST(UniformCopyConstructor, CopiesData) {
  CW::Renderer::Uniform source;
  source.setUniformData(createUniformData("u_float"));

  CW::Renderer::Uniform copy(source);

  EXPECT_EQ(copy.uniform_data.getData().size(), 1u);
  EXPECT_EQ(copy.uniform_data.getData().count("u_float"), 1u);
};

TEST(UniformCopyConstructor, DoesNotShareGPUObjects) {
  CW::Renderer::Uniform source;
  source.compile();

  CW::Renderer::Uniform copy(source);

  EXPECT_EQ(copy.UBO, 0u);
};

TEST(UniformCopyConstructor, DestroyingCopyDoesNotDeleteSourceBuffer) {
  CW::Renderer::Uniform source;
  source.compile();

  const GLuint ubo = source.UBO;

  {
    CW::Renderer::Uniform copy(source);
  };

  EXPECT_EQ(glIsBuffer(ubo), GL_TRUE);
};

TEST(UniformCopyAssignment, CopiesData) {
  CW::Renderer::Uniform source;
  CW::Renderer::Uniform target;

  source.setUniformData(createUniformData("u_float"));

  target = source;

  EXPECT_EQ(target.uniform_data.getData().count("u_float"), 1u);
};

TEST(UniformCopyAssignment, DestroysPreviousGPUObjects) {
  CW::Renderer::Uniform source;
  CW::Renderer::Uniform target;

  source.compile();
  target.compile();

  const GLuint old_ubo = target.UBO;

  target = source;

  EXPECT_EQ(glIsBuffer(old_ubo), GL_FALSE);
  EXPECT_EQ(target.UBO, 0u);
};

TEST(UniformCopyAssignment, DoesNotShareGPUObjects) {
  CW::Renderer::Uniform source;
  CW::Renderer::Uniform target;

  source.compile();

  const GLuint ubo = source.UBO;

  target = source;
  target.destroy();

  EXPECT_EQ(glIsBuffer(ubo), GL_TRUE);
};

TEST(UniformCopyAssignment, SelfAssignmentKeepsState) {
  CW::Renderer::Uniform uniform;
  uniform.compile();

  const GLuint ubo = uniform.UBO;

  CW::Renderer::Uniform& alias = uniform;
  uniform = alias;

  EXPECT_EQ(uniform.UBO, ubo);
  EXPECT_EQ(glIsBuffer(ubo), GL_TRUE);
};

// move
TEST(UniformMoveConstructor, TransfersGPUObject) {
  CW::Renderer::Uniform source;
  source.setUniformData(createUniformData("u_float"));
  source.compile();

  const GLuint ubo = source.UBO;

  CW::Renderer::Uniform moved(std::move(source));

  EXPECT_EQ(moved.UBO, ubo);
  EXPECT_EQ(moved.uniform_data.getData().count("u_float"), 1u);
  EXPECT_EQ(source.UBO, 0u);
  EXPECT_EQ(glIsBuffer(ubo), GL_TRUE);
};

TEST(UniformMoveConstructor, DestroyingMovedFromDoesNotDeleteBuffer) {
  GLuint ubo;
  CW::Renderer::Uniform moved;

  {
    CW::Renderer::Uniform source;
    source.compile();
    ubo = source.UBO;

    moved = std::move(source);
  };

  EXPECT_EQ(glIsBuffer(ubo), GL_TRUE);
};

TEST(UniformMoveAssignment, DeletesTargetAndTransfersSourceBuffer) {
  CW::Renderer::Uniform source;
  CW::Renderer::Uniform target;

  source.compile();
  target.compile();

  const GLuint source_ubo = source.UBO;
  const GLuint target_ubo = target.UBO;

  target = std::move(source);

  EXPECT_EQ(glIsBuffer(target_ubo), GL_FALSE);

  EXPECT_EQ(target.UBO, source_ubo);
  EXPECT_EQ(glIsBuffer(source_ubo), GL_TRUE);
  EXPECT_EQ(source.UBO, 0u);
};

TEST(UniformMoveAssignment, SelfAssignmentKeepsBuffer) {
  CW::Renderer::Uniform uniform;
  uniform.compile();

  const GLuint ubo = uniform.UBO;

  CW::Renderer::Uniform& alias = uniform;
  uniform = std::move(alias);

  EXPECT_EQ(uniform.UBO, ubo);
  EXPECT_EQ(glIsBuffer(ubo), GL_TRUE);
};



// =============================
// ======= Data Control ========
// =============================
TEST(UniformSetUniformData, StoresData) {
  CW::Renderer::Uniform uniform;

  uniform.setUniformData(createUniformData("u_float"));

  EXPECT_EQ(uniform.uniform_data.getData().size(), 1u);
  EXPECT_EQ(uniform.uniform_data.getData().count("u_float"), 1u);
};

TEST(UniformSetUniformData, ReplacesPreviousData) {
  CW::Renderer::Uniform uniform;

  uniform.setUniformData(createUniformData("u_float"));
  uniform.setUniformData(createUniformData("u_int"));

  EXPECT_EQ(uniform.uniform_data.getData().size(), 1u);
  EXPECT_EQ(uniform.uniform_data.getData().count("u_float"), 0u);
  EXPECT_EQ(uniform.uniform_data.getData().count("u_int"), 1u);
};

TEST(UniformGetUniformData, ReturnsStoredData) {
  CW::Renderer::Uniform uniform;
  uniform.setUniformData(createUniformData("u_float"));

  EXPECT_EQ(uniform.getUniformData().getData().size(), 1u);
  EXPECT_EQ(uniform.getUniformData().getData().count("u_float"), 1u);
};

TEST(UniformGetUniformData, ReturnsIndependentCopy) {
  CW::Renderer::Uniform uniform;
  uniform.setUniformData(createUniformData("u_float"));

  CW::Renderer::Shared::UniformData copy = uniform.getUniformData();
  copy["u_int"];

  EXPECT_EQ(uniform.uniform_data.getData().size(), 1u);
};



// =============================
// ========= Compile ===========
// =============================
TEST(UniformCompile, CreatesBuffer) {
  CW::Renderer::Uniform uniform;
  uniform.compile();

  EXPECT_NE(uniform.UBO, 0u);
  EXPECT_EQ(glIsBuffer(uniform.UBO), GL_TRUE);
};

TEST(UniformCompile, WorksWithEmptyData) {
  CW::Renderer::Uniform uniform;

  while(glGetError() != GL_NO_ERROR);

  EXPECT_NO_THROW(uniform.compile());
  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(UniformCompile, LeavesBufferUnbound) {
  CW::Renderer::Uniform uniform;
  uniform.setUniformData(createUniformData("u_float"));
  uniform.compile();

  EXPECT_EQ(boundUniformBuffer(), 0);
};

TEST(UniformCompile, ProducesNoGLError) {
  CW::Renderer::Uniform uniform;
  uniform.setUniformData(createUniformData("u_float"));

  while(glGetError() != GL_NO_ERROR);

  uniform.compile();

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(UniformCompile, RecompileDeletesPreviousBuffer) {
  CW::Renderer::Uniform uniform;
  uniform.compile();

  const GLuint old_ubo = uniform.UBO;

  uniform.compile();

  // the driver may reuse the freed name, so only check when it differs
  if(uniform.UBO != old_ubo)
    EXPECT_EQ(glIsBuffer(old_ubo), GL_FALSE);

  EXPECT_EQ(glIsBuffer(uniform.UBO), GL_TRUE);
};



// =============================
// ========= Destroy ===========
// =============================
TEST(UniformDestroy, DeletesBufferAndResetsHandle) {
  CW::Renderer::Uniform uniform;
  uniform.compile();

  const GLuint ubo = uniform.UBO;

  uniform.destroy();

  EXPECT_EQ(glIsBuffer(ubo), GL_FALSE);
  EXPECT_EQ(uniform.UBO, 0u);
};

TEST(UniformDestroy, KeepsUniformData) {
  CW::Renderer::Uniform uniform;
  uniform.setUniformData(createUniformData("u_float"));
  uniform.compile();

  uniform.destroy();

  EXPECT_EQ(uniform.uniform_data.getData().size(), 1u);
};

TEST(UniformDestroy, CanBeCalledMultipleTimes) {
  CW::Renderer::Uniform uniform;
  uniform.compile();

  uniform.destroy();
  uniform.destroy();
  uniform.destroy();

  EXPECT_EQ(uniform.UBO, 0u);
};

TEST(UniformDestroy, BeforeCompileDoesNothing) {
  CW::Renderer::Uniform uniform;

  while(glGetError() != GL_NO_ERROR);

  EXPECT_NO_THROW(uniform.destroy());
  EXPECT_EQ(glGetError(), GL_NO_ERROR);
  EXPECT_EQ(uniform.UBO, 0u);
};

TEST(UniformDestroy, AllowsRecompileAfterDestroy) {
  CW::Renderer::Uniform uniform;

  uniform.compile();
  uniform.destroy();
  uniform.compile();

  EXPECT_NE(uniform.UBO, 0u);
  EXPECT_EQ(glIsBuffer(uniform.UBO), GL_TRUE);
};



// =============================
// ============ Bind ===========
// =============================
TEST(UniformBind, CreatesBufferWhenMissing) {
  EmptyProgram fixture;
  ASSERT_TRUE(fixture.linked);

  CW::Renderer::Uniform uniform;

  ASSERT_EQ(uniform.UBO, 0u);

  GLuint program = fixture.program;
  uniform.bind(program);

  EXPECT_NE(uniform.UBO, 0u);
  EXPECT_EQ(glIsBuffer(uniform.UBO), GL_TRUE);
};

TEST(UniformBind, DoesNotRecompileExistingBuffer) {
  EmptyProgram fixture;
  ASSERT_TRUE(fixture.linked);

  CW::Renderer::Uniform uniform;
  uniform.compile();

  const GLuint ubo = uniform.UBO;

  GLuint program = fixture.program;
  uniform.bind(program);

  EXPECT_EQ(uniform.UBO, ubo);
};

TEST(UniformBind, EmptyDataProducesNoGLError) {
  EmptyProgram fixture;
  ASSERT_TRUE(fixture.linked);

  CW::Renderer::Uniform uniform;

  while(glGetError() != GL_NO_ERROR);

  GLuint program = fixture.program;
  uniform.bind(program);

  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(UniformBind, UnknownNameIsIgnored) {
  EmptyProgram fixture;
  ASSERT_TRUE(fixture.linked);

  CW::Renderer::Uniform uniform;
  uniform.setUniformData(createUniformData("does_not_exist"));

  while(glGetError() != GL_NO_ERROR);

  GLuint program = fixture.program;

  EXPECT_NO_THROW(uniform.bind(program));
  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};
