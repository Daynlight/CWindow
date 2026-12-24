// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <vector>
#include <cstring>
#include <type_traits>

#define private public
#define protected public

#include "CWindow/Renderer/OpenGL/Shader/SSBO/Shader.h"
#include "CWindow/Renderer/OpenGL/Shader/Compute/Shader.h"

#undef private
#undef protected



namespace {

template<typename T>
std::vector<T> readBackBuffer(GLuint buffer, size_t count) {
  std::vector<T> result(count);

  glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
  glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, count * sizeof(T), result.data());
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

  return result;
};

GLint indexedBinding(GLuint index) {
  GLint current = -1;
  glGetIntegeri_v(GL_SHADER_STORAGE_BUFFER_BINDING, index, &current);
  return current;
};

const std::string store_sum_source = R"(
#version 430 core
layout(local_size_x = 1) in;
layout(std430, binding = 0) buffer A { float a[]; };
layout(std430, binding = 1) buffer B { float b[]; };
layout(std430, binding = 2) buffer C { float c[]; };
void main() {
  uint i = gl_GlobalInvocationID.x;
  c[i] = a[i] + b[i];
}
)";

const std::string store_double_source = R"(
#version 430 core
layout(local_size_x = 1) in;
layout(std430, binding = 0) buffer Data { float values[]; };
void main() {
  values[gl_GlobalInvocationID.x] *= 2.0;
}
)";

};



// =============================
// ======= Constructors ========
// =============================
TEST(GPUStoreDefaultConstructor, InitializesAsNotCreated) {
  CW::Renderer::GPUStore store;

  EXPECT_EQ(store.SSBO, 0u);
  EXPECT_FALSE(store.is_created);
  EXPECT_EQ(store.data_size, 0u);
  EXPECT_EQ(store.slot, 0u);
};

TEST(GPUStoreTraits, IsMoveOnly) {
  EXPECT_FALSE(std::is_copy_constructible<CW::Renderer::GPUStore>::value);
  EXPECT_FALSE(std::is_copy_assignable<CW::Renderer::GPUStore>::value);
  EXPECT_TRUE(std::is_nothrow_move_constructible<CW::Renderer::GPUStore>::value);
  EXPECT_TRUE(std::is_nothrow_move_assignable<CW::Renderer::GPUStore>::value);
};

TEST(GPUStoreMoveConstructor, TransfersGPUObject) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f, 4.0f};

  CW::Renderer::GPUStore source;
  source.set(values);

  const GLuint ssbo = source.SSBO;
  const size_t size = source.data_size;

  CW::Renderer::GPUStore moved(std::move(source));

  EXPECT_EQ(moved.SSBO, ssbo);
  EXPECT_TRUE(moved.is_created);
  EXPECT_EQ(moved.data_size, size);

  EXPECT_EQ(source.SSBO, 0u);
  EXPECT_FALSE(source.is_created);
  EXPECT_EQ(source.data_size, 0u);
  EXPECT_EQ(source.slot, 0u);

  EXPECT_EQ(glIsBuffer(ssbo), GL_TRUE);
};

TEST(GPUStoreMoveConstructor, PreservesSlot) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore source;
  source.set(values);
  source.bind(3);

  CW::Renderer::GPUStore moved(std::move(source));

  EXPECT_EQ(moved.slot, 3u);
  EXPECT_EQ(source.slot, 0u);

  moved.unbind();
};

TEST(GPUStoreMoveConstructor, KeepsDataReadable) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f};

  CW::Renderer::GPUStore source;
  source.set(values);

  CW::Renderer::GPUStore moved(std::move(source));

  std::vector<float> result;
  moved.get(result);

  EXPECT_EQ(result, values);
};

TEST(GPUStoreMoveAssignment, DeletesTargetAndTransfersSource) {
  std::vector<float> first = {1.0f, 2.0f};
  std::vector<float> second = {3.0f, 4.0f, 5.0f};

  CW::Renderer::GPUStore source;
  CW::Renderer::GPUStore target;

  source.set(first);
  target.set(second);

  const GLuint source_ssbo = source.SSBO;
  const GLuint target_ssbo = target.SSBO;
  const size_t source_size = source.data_size;

  target = std::move(source);

  EXPECT_EQ(glIsBuffer(target_ssbo), GL_FALSE);

  EXPECT_EQ(target.SSBO, source_ssbo);
  EXPECT_TRUE(target.is_created);
  EXPECT_EQ(target.data_size, source_size);
  EXPECT_EQ(glIsBuffer(source_ssbo), GL_TRUE);

  EXPECT_EQ(source.SSBO, 0u);
  EXPECT_FALSE(source.is_created);
  EXPECT_EQ(source.data_size, 0u);
  EXPECT_EQ(source.slot, 0u);
};

TEST(GPUStoreMoveAssignment, FromUncreatedStoreDestroysTarget) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore source;
  CW::Renderer::GPUStore target;

  target.set(values);

  const GLuint target_ssbo = target.SSBO;

  target = std::move(source);

  EXPECT_EQ(glIsBuffer(target_ssbo), GL_FALSE);
  EXPECT_EQ(target.SSBO, 0u);
  EXPECT_FALSE(target.is_created);
  EXPECT_EQ(target.data_size, 0u);
};

TEST(GPUStoreMoveAssignment, SelfAssignmentKeepsBuffer) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  const GLuint ssbo = store.SSBO;
  const size_t size = store.data_size;

  CW::Renderer::GPUStore& alias = store;
  store = std::move(alias);

  EXPECT_EQ(store.SSBO, ssbo);
  EXPECT_TRUE(store.is_created);
  EXPECT_EQ(store.data_size, size);
  EXPECT_EQ(glIsBuffer(ssbo), GL_TRUE);
};

TEST(GPUStoreDestructor, DeletesGPUObject) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f};

  GLuint ssbo;

  {
    CW::Renderer::GPUStore store;
    store.set(values);

    ssbo = store.SSBO;

    ASSERT_EQ(glIsBuffer(ssbo), GL_TRUE);
  };

  EXPECT_EQ(glIsBuffer(ssbo), GL_FALSE);
};



// =============================
// ========== Create ===========
// =============================
TEST(GPUStoreCreate, GeneratesBufferName) {
  CW::Renderer::GPUStore store;
  store.create();

  EXPECT_TRUE(store.is_created);
  EXPECT_NE(store.SSBO, 0u);

  // glGenBuffers only reserves a name, the object exists after the first bind
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, store.SSBO);
  EXPECT_EQ(glIsBuffer(store.SSBO), GL_TRUE);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
};

TEST(GPUStoreCreate, CalledTwiceReplacesBuffer) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  const GLuint old_ssbo = store.SSBO;

  store.create();

  // the driver may reuse the freed name, so check the old content is gone instead of comparing ids
  GLint size = -1;

  glBindBuffer(GL_SHADER_STORAGE_BUFFER, store.SSBO);
  glGetBufferParameteriv(GL_SHADER_STORAGE_BUFFER, GL_BUFFER_SIZE, &size);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

  EXPECT_TRUE(store.is_created);
  EXPECT_NE(store.SSBO, 0u);
  EXPECT_EQ(store.data_size, 0u);
  EXPECT_EQ(size, 0);

  if(store.SSBO != old_ssbo)
    EXPECT_EQ(glIsBuffer(old_ssbo), GL_FALSE);
};



// =============================
// ========== Destroy ==========
// =============================
TEST(GPUStoreDestroy, DeletesBufferAndResetsState) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  const GLuint ssbo = store.SSBO;

  store.destroy();

  EXPECT_EQ(glIsBuffer(ssbo), GL_FALSE);

  EXPECT_EQ(store.SSBO, 0u);
  EXPECT_FALSE(store.is_created);
  EXPECT_EQ(store.data_size, 0u);
  EXPECT_EQ(store.slot, 0u);
};

TEST(GPUStoreDestroy, ResetsSlot) {
  std::vector<float> values = {1.0f};

  CW::Renderer::GPUStore store;
  store.set(values);
  store.bind(2);

  store.destroy();

  EXPECT_EQ(store.slot, 0u);
};

TEST(GPUStoreDestroy, CanBeCalledMultipleTimes) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  store.destroy();
  store.destroy();
  store.destroy();

  EXPECT_EQ(store.SSBO, 0u);
  EXPECT_FALSE(store.is_created);
};

TEST(GPUStoreDestroy, BeforeCreateDoesNothing) {
  CW::Renderer::GPUStore store;

  EXPECT_NO_THROW(store.destroy());
  EXPECT_FALSE(store.is_created);
  EXPECT_EQ(store.SSBO, 0u);
};

TEST(GPUStoreDestroy, AllowsRecreateAfterDestroy) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore store;

  store.set(values);
  store.destroy();
  store.set(values);

  EXPECT_TRUE(store.is_created);
  EXPECT_EQ(glIsBuffer(store.SSBO), GL_TRUE);
};



// =============================
// ============ Set ============
// =============================
TEST(GPUStoreSet, CreatesBufferAutomatically) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f};

  CW::Renderer::GPUStore store;

  ASSERT_FALSE(store.is_created);

  store.set(values);

  EXPECT_TRUE(store.is_created);
  EXPECT_NE(store.SSBO, 0u);
  EXPECT_EQ(glIsBuffer(store.SSBO), GL_TRUE);
};

TEST(GPUStoreSet, StoresSizeInBytes) {
  std::vector<float> floats = {1.0f, 2.0f, 3.0f, 4.0f};
  std::vector<char> bytes = {1, 2, 3, 4, 5};

  CW::Renderer::GPUStore first;
  CW::Renderer::GPUStore second;

  first.set(floats);
  second.set(bytes);

  EXPECT_EQ(first.data_size, 4u * sizeof(float));
  EXPECT_EQ(second.data_size, 5u * sizeof(char));
};

TEST(GPUStoreSet, UploadsCorrectBufferSize) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  GLint size = 0;

  glBindBuffer(GL_SHADER_STORAGE_BUFFER, store.SSBO);
  glGetBufferParameteriv(GL_SHADER_STORAGE_BUFFER, GL_BUFFER_SIZE, &size);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

  EXPECT_EQ(size, static_cast<GLint>(values.size() * sizeof(float)));
};

TEST(GPUStoreSet, UploadsExactData) {
  std::vector<float> values = {1.5f, -2.5f, 3.25f, 0.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  EXPECT_EQ(readBackBuffer<float>(store.SSBO, values.size()), values);
};

TEST(GPUStoreSet, ReplacesPreviousData) {
  std::vector<float> first = {1.0f, 2.0f, 3.0f, 4.0f};
  std::vector<float> second = {9.0f, 8.0f};

  CW::Renderer::GPUStore store;
  store.set(first);
  store.set(second);

  GLint size = 0;

  glBindBuffer(GL_SHADER_STORAGE_BUFFER, store.SSBO);
  glGetBufferParameteriv(GL_SHADER_STORAGE_BUFFER, GL_BUFFER_SIZE, &size);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

  EXPECT_EQ(store.data_size, second.size() * sizeof(float));
  EXPECT_EQ(size, static_cast<GLint>(second.size() * sizeof(float)));
  EXPECT_EQ(readBackBuffer<float>(store.SSBO, second.size()), second);
};

TEST(GPUStoreSet, ReusesBufferOnSecondSet) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  const GLuint ssbo = store.SSBO;

  store.set(values);

  EXPECT_EQ(store.SSBO, ssbo);
};

TEST(GPUStoreSet, EmptyVectorDoesNothing) {
  std::vector<float> empty;

  CW::Renderer::GPUStore store;
  store.set(empty);

  EXPECT_FALSE(store.is_created);
  EXPECT_EQ(store.SSBO, 0u);
  EXPECT_EQ(store.data_size, 0u);
};

TEST(GPUStoreSet, EmptyVectorKeepsPreviousData) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f};
  std::vector<float> empty;

  CW::Renderer::GPUStore store;
  store.set(values);
  store.set(empty);

  EXPECT_EQ(store.data_size, values.size() * sizeof(float));
  EXPECT_EQ(readBackBuffer<float>(store.SSBO, values.size()), values);
};

TEST(GPUStoreSet, LeavesBufferUnbound) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  GLint current = -1;
  glGetIntegerv(GL_SHADER_STORAGE_BUFFER_BINDING, &current);

  EXPECT_EQ(current, 0);
};

TEST(GPUStoreSet, SupportsCustomStructs) {
  struct Particle {
    float position[4];
    float velocity[4];
  };

  std::vector<Particle> particles(3);

  for(size_t i = 0; i < particles.size(); i++) {
    for(int j = 0; j < 4; j++) {
      particles[i].position[j] = static_cast<float>(i * 10 + j);
      particles[i].velocity[j] = static_cast<float>(i * 100 + j);
    };
  };

  CW::Renderer::GPUStore store;
  store.set(particles);

  std::vector<Particle> result = readBackBuffer<Particle>(store.SSBO, particles.size());

  EXPECT_EQ(store.data_size, particles.size() * sizeof(Particle));
  EXPECT_EQ(std::memcmp(result.data(), particles.data(), particles.size() * sizeof(Particle)), 0);
};



// =============================
// ============ Get ============
// =============================
TEST(GPUStoreGet, RoundTripsData) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f, 4.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  std::vector<float> result;
  store.get(result);

  EXPECT_EQ(result, values);
};

TEST(GPUStoreGet, ResizesOutputVector) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f, 4.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  std::vector<float> larger(10, -1.0f);
  std::vector<float> smaller(1, -1.0f);

  store.get(larger);
  store.get(smaller);

  EXPECT_EQ(larger, values);
  EXPECT_EQ(smaller, values);
};

TEST(GPUStoreGet, ReturnsEarlyWhenNotCreated) {
  CW::Renderer::GPUStore store;

  std::vector<float> result = {7.0f, 8.0f, 9.0f};

  store.get(result);

  EXPECT_EQ(result, (std::vector<float>{7.0f, 8.0f, 9.0f}));
};

TEST(GPUStoreGet, CreatedButEmptyStoreReturnsEmptyVector) {
  CW::Renderer::GPUStore store;
  store.create();

  std::vector<float> result = {1.0f, 2.0f};

  while(glGetError() != GL_NO_ERROR);

  store.get(result);

  EXPECT_TRUE(result.empty());
  EXPECT_EQ(glGetError(), GL_NO_ERROR);
};

TEST(GPUStoreGet, ReadsStoredBytesAsDifferentType) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f, 4.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  std::vector<char> result;
  store.get(result);

  ASSERT_EQ(result.size(), values.size() * sizeof(float));
  EXPECT_EQ(std::memcmp(result.data(), values.data(), result.size()), 0);
};

TEST(GPUStoreGet, PartialTrailingElementStaysInsideOutputVector) {
  // 6 bytes read as 4-byte ints: only one whole int fits.
  // Run under ASAN: get() currently asks GL for data_size (6) bytes, not 4.
  std::vector<char> bytes = {1, 2, 3, 4, 5, 6};

  CW::Renderer::GPUStore store;
  store.set(bytes);

  std::vector<int> result;
  store.get(result);

  ASSERT_EQ(result.size(), 1u);
  EXPECT_EQ(std::memcmp(result.data(), bytes.data(), sizeof(int)), 0);
};

TEST(GPUStoreGet, LeavesBufferUnbound) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  std::vector<float> result;
  store.get(result);

  GLint current = -1;
  glGetIntegerv(GL_SHADER_STORAGE_BUFFER_BINDING, &current);

  EXPECT_EQ(current, 0);
};



// =============================
// ======== Bind/Unbind ========
// =============================
TEST(GPUStoreBind, StoresSlot) {
  std::vector<float> values = {1.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  store.bind(3);

  EXPECT_EQ(store.slot, 3u);

  store.unbind();
};

TEST(GPUStoreBind, DefaultsToSlotZero) {
  std::vector<float> values = {1.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  store.bind();

  EXPECT_EQ(store.slot, 0u);
  EXPECT_EQ(indexedBinding(0), static_cast<GLint>(store.SSBO));

  store.unbind();
};

TEST(GPUStoreBind, BindsBufferToIndexedPoint) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore store;
  store.set(values);

  store.bind(2);

  EXPECT_EQ(indexedBinding(2), static_cast<GLint>(store.SSBO));

  store.unbind();
};

TEST(GPUStoreBind, UncreatedStoreBindsNothing) {
  CW::Renderer::GPUStore store;

  store.bind(1);

  EXPECT_EQ(store.slot, 1u);
  EXPECT_EQ(indexedBinding(1), 0);
};

TEST(GPUStoreUnbind, ClearsBindingAndSlot) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore store;
  store.set(values);
  store.bind(2);

  ASSERT_EQ(indexedBinding(2), static_cast<GLint>(store.SSBO));

  store.unbind();

  EXPECT_EQ(indexedBinding(2), 0);
  EXPECT_EQ(store.slot, 0u);
};

TEST(GPUStoreUnbind, DoesNotTouchBindingOwnedByAnotherStore) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::GPUStore first;
  CW::Renderer::GPUStore second;

  first.set(values);
  second.set(values);

  first.bind(1);
  second.bind(1);

  first.unbind();

  EXPECT_EQ(indexedBinding(1), static_cast<GLint>(second.SSBO));

  second.unbind();
};

TEST(GPUStoreUnbind, UncreatedStoreOnlyResetsSlot) {
  CW::Renderer::GPUStore store;

  store.bind(3);
  store.unbind();

  EXPECT_EQ(store.slot, 0u);
};

TEST(GPUStoreUnbind, CanBeCalledMultipleTimes) {
  std::vector<float> values = {1.0f};

  CW::Renderer::GPUStore store;
  store.set(values);
  store.bind(1);

  EXPECT_NO_THROW(store.unbind());
  EXPECT_NO_THROW(store.unbind());
  EXPECT_NO_THROW(store.unbind());

  EXPECT_EQ(indexedBinding(1), 0);
};



// =============================
// ====== With ComputeShader ===
// =============================
TEST(GPUStoreComputeShader, ShaderModifiesStoreContent) {
  std::vector<float> values = {1.0f, 2.0f, 3.0f, 4.0f};

  CW::Renderer::ComputeShader shader(store_double_source);

  std::vector<CW::Renderer::GPUStore> stores(1);
  stores[0].set(values);

  shader.run(stores, static_cast<unsigned int>(values.size()));

  std::vector<float> result;
  stores[0].get(result);

  EXPECT_EQ(result, (std::vector<float>{2.0f, 4.0f, 6.0f, 8.0f}));
};

TEST(GPUStoreComputeShader, ShaderReadsMultipleStores) {
  std::vector<float> a = {1.0f, 2.0f, 3.0f};
  std::vector<float> b = {10.0f, 20.0f, 30.0f};
  std::vector<float> c = {0.0f, 0.0f, 0.0f};

  CW::Renderer::ComputeShader shader(store_sum_source);

  std::vector<CW::Renderer::GPUStore> stores(3);
  stores[0].set(a);
  stores[1].set(b);
  stores[2].set(c);

  shader.run(stores, static_cast<unsigned int>(c.size()));

  std::vector<float> result;
  stores[2].get(result);

  EXPECT_EQ(shader.data_size, 3u);
  EXPECT_EQ(result, (std::vector<float>{11.0f, 22.0f, 33.0f}));

  // inputs must stay untouched
  std::vector<float> input;
  stores[0].get(input);
  EXPECT_EQ(input, a);
};

TEST(GPUStoreComputeShader, RunBindsStoresToTheirIndex) {
  std::vector<float> values = {1.0f, 2.0f};

  CW::Renderer::ComputeShader shader(store_double_source);

  std::vector<CW::Renderer::GPUStore> stores(1);
  stores[0].set(values);

  shader.run(stores, 2);

  EXPECT_EQ(stores[0].slot, 0u);
  EXPECT_EQ(indexedBinding(0), static_cast<GLint>(stores[0].SSBO));

  stores[0].unbind();
};
