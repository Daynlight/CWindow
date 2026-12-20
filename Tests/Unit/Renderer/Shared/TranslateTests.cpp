// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <type_traits>
#include <variant>

#include "CWindow/Renderer/Shared/Translate.h" 



namespace {

using Variants = CW::Renderer::Shared::UniformDataVariants;

template<size_t I>
using Alternative = std::variant_alternative_t<I, Variants>;

};



// =============================
// ========== Enums ============
// =============================
TEST(SharedMeshDataTypeEnum, KeepsDeclarationOrder) {
  using T = CW::Renderer::Shared::MeshDataType;

  EXPECT_EQ(static_cast<int>(T::Float), 0);
  EXPECT_EQ(static_cast<int>(T::Int), 1);
  EXPECT_EQ(static_cast<int>(T::UInt), 2);
  EXPECT_EQ(static_cast<int>(T::Byte), 3);
  EXPECT_EQ(static_cast<int>(T::UByte), 4);
};

TEST(SharedMeshDataTypeEnum, IsScoped) {
  EXPECT_FALSE((std::is_convertible<CW::Renderer::Shared::MeshDataType, int>::value));
};

TEST(SharedRenderTypeEnum, KeepsDeclarationOrder) {
  using T = CW::Renderer::Shared::RenderType;

  EXPECT_EQ(static_cast<int>(T::Triangles), 0);
  EXPECT_EQ(static_cast<int>(T::Lines), 1);
  EXPECT_EQ(static_cast<int>(T::Points), 2);
  EXPECT_EQ(static_cast<int>(T::TriangleStrip), 3);
  EXPECT_EQ(static_cast<int>(T::LineStrip), 4);
};

TEST(SharedRenderTypeEnum, IsScoped) {
  EXPECT_FALSE((std::is_convertible<CW::Renderer::Shared::RenderType, int>::value));
};



// =============================
// ===== UniformDataVariants ===
// =============================
TEST(UniformDataVariantsAlternatives, HasFifteenAlternatives) {
  EXPECT_EQ(std::variant_size<Variants>::value, 15u);
};

TEST(UniformDataVariantsAlternatives, IntegerAlternativesComeFirst) {
  EXPECT_TRUE((std::is_same<Alternative<0>, int>::value));
  EXPECT_TRUE((std::is_same<Alternative<1>, glm::ivec2>::value));
  EXPECT_TRUE((std::is_same<Alternative<2>, glm::ivec3>::value));
  EXPECT_TRUE((std::is_same<Alternative<3>, glm::ivec4>::value));
};

TEST(UniformDataVariantsAlternatives, FloatAlternatives) {
  EXPECT_TRUE((std::is_same<Alternative<4>, float>::value));
  EXPECT_TRUE((std::is_same<Alternative<5>, glm::vec2>::value));
  EXPECT_TRUE((std::is_same<Alternative<6>, glm::vec3>::value));
  EXPECT_TRUE((std::is_same<Alternative<7>, glm::vec4>::value));
};

TEST(UniformDataVariantsAlternatives, DoubleAlternatives) {
  EXPECT_TRUE((std::is_same<Alternative<8>, double>::value));
  EXPECT_TRUE((std::is_same<Alternative<9>, glm::dvec2>::value));
  EXPECT_TRUE((std::is_same<Alternative<10>, glm::dvec3>::value));
  EXPECT_TRUE((std::is_same<Alternative<11>, glm::dvec4>::value));
};

TEST(UniformDataVariantsAlternatives, MatrixAlternativesComeLast) {
  EXPECT_TRUE((std::is_same<Alternative<12>, glm::mat2>::value));
  EXPECT_TRUE((std::is_same<Alternative<13>, glm::mat3>::value));
  EXPECT_TRUE((std::is_same<Alternative<14>, glm::mat4>::value));
};

TEST(UniformDataVariantsBehavior, DefaultHoldsInt) {
  Variants value;

  EXPECT_EQ(value.index(), 0u);
  EXPECT_EQ(std::get<int>(value), 0);
};

TEST(UniformDataVariantsBehavior, FloatLiteralSelectsFloatAlternative) {
  Variants value = 0.0f;

  EXPECT_EQ(value.index(), 4u);
};

TEST(UniformDataVariantsBehavior, DoubleLiteralSelectsDoubleAlternative) {
  Variants value = 0.0;

  EXPECT_EQ(value.index(), 8u);
};

TEST(UniformDataVariantsBehavior, StoresVectorsAndMatrices) {
  Variants vector = glm::vec3(1.0f, 2.0f, 3.0f);
  Variants matrix = glm::mat4(2.0f);

  EXPECT_EQ(std::get<glm::vec3>(vector), glm::vec3(1.0f, 2.0f, 3.0f));
  EXPECT_EQ(std::get<glm::mat4>(matrix), glm::mat4(2.0f));
};

TEST(UniformDataVariantsBehavior, WrongAlternativeThrows) {
  Variants value = 1.5f;

  EXPECT_THROW(std::get<int>(value), std::bad_variant_access);
};
