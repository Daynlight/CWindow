// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#define private public
#define protected public

#include "CWindow/Renderer/Shared/MeshLoader/MeshLoader.h"

#undef private
#undef protected



// no GL context needed: MeshLoader only uses assimp and GL type aliases

namespace {

struct TempFile {
  std::filesystem::path path;

  TempFile(const std::string& name, const std::string& text) {
    path = std::filesystem::temp_directory_path() / ("cw_mesh_loader_" + name);

    std::ofstream out(path, std::ios::binary);
    out << text;
  };

  ~TempFile() {
    std::error_code error;
    std::filesystem::remove(path, error);
  };
};

const std::string triangle_obj = R"(
v -1 -1 0
v 1 -1 0
v 0 1 0
vn 0 0 1
vt 0 0
vt 1 0
vt 0.5 1
f 1/1/1 2/2/1 3/3/1
)";

const std::string bare_triangle_obj = R"(
v -1 -1 0
v 1 -1 0
v 0 1 0
f 1 2 3
)";

const std::string quad_obj = R"(
v 0 0 0
v 1 0 0
v 1 1 0
v 0 1 0
f 1 2 3 4
)";

const std::string two_objects_obj = R"(
o first
v 0 0 0
v 1 0 0
v 0 1 0
f 1 2 3
o second
v 5 5 5
v 6 5 5
v 5 6 5
f 4 5 6
)";

std::string triangleWithMaterial(const std::string& mtl_name) {
  return "mtllib " + mtl_name + "\nv -1 -1 0\nv 1 -1 0\nv 0 1 0\nvn 0 0 1\nvt 0 0\nvt 1 0\nvt 0.5 1\n"
         "usemtl test\nf 1/1/1 2/2/1 3/3/1\n";
};

void expectNear(const std::vector<float>& actual, const std::vector<float>& expected, float eps = 1e-5f) {
  ASSERT_EQ(actual.size(), expected.size());

  for(size_t i = 0; i < actual.size(); i++)
    EXPECT_NEAR(actual[i], expected[i], eps) << "index " << i;
};

};



// =============================
// ======= Constructors ========
// =============================
TEST(MeshLoaderDefaults, StartsEmpty) {
  CW::MeshLoader loader;

  EXPECT_TRUE(loader.vertices.empty());
  EXPECT_TRUE(loader.indices.empty());
  EXPECT_TRUE(loader.normals.empty());
  EXPECT_TRUE(loader.uvs.empty());
  EXPECT_TRUE(loader.tangents.empty());
  EXPECT_TRUE(loader.bitangents.empty());
  EXPECT_TRUE(loader.colors.empty());
};

TEST(MeshLoaderDefaults, StartsWithDefaultMaterial) {
  CW::MeshLoader loader;
  CW::PBRMaterial defaults;

  EXPECT_EQ(loader.material.albedo, defaults.albedo);
  EXPECT_EQ(loader.material.metallic, defaults.metallic);
  EXPECT_EQ(loader.material.roughness, defaults.roughness);
  EXPECT_EQ(loader.material.emission_color, defaults.emission_color);
  EXPECT_EQ(loader.material.emission_strength, defaults.emission_strength);
  EXPECT_EQ(loader.material.ambient_occlusion, defaults.ambient_occlusion);
};



// =============================
// ========= LoadModel =========
// =============================
TEST(MeshLoaderLoadModel, LoadsVerticesWithWComponent) {
  TempFile file("vertices.obj", triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  expectNear(loader.vertices, {-1.0f, -1.0f, 0.0f, 1.0f,
                                1.0f, -1.0f, 0.0f, 1.0f,
                                0.0f,  1.0f, 0.0f, 1.0f});
};

TEST(MeshLoaderLoadModel, LoadsIndices) {
  TempFile file("indices.obj", triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  EXPECT_EQ(loader.indices, (std::vector<unsigned int>{0, 1, 2}));
};

TEST(MeshLoaderLoadModel, LoadsNormals) {
  TempFile file("normals.obj", triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  expectNear(loader.normals, {0.0f, 0.0f, 1.0f,
                              0.0f, 0.0f, 1.0f,
                              0.0f, 0.0f, 1.0f});
};

TEST(MeshLoaderLoadModel, LoadsUVsWithFlippedV) {
  TempFile file("uvs.obj", triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  // aiProcess_FlipUVs turns v into 1 - v
  expectNear(loader.uvs, {0.0f, 1.0f,
                          1.0f, 1.0f,
                          0.5f, 0.0f});
};

TEST(MeshLoaderLoadModel, GeneratesTangentsAndBitangents) {
  TempFile file("tangents.obj", triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  ASSERT_EQ(loader.tangents.size(), 9u);
  ASSERT_EQ(loader.bitangents.size(), 9u);

  for(size_t i = 0; i < 9; i += 3) {
    const glm::vec3 tangent(loader.tangents[i], loader.tangents[i + 1], loader.tangents[i + 2]);
    const glm::vec3 bitangent(loader.bitangents[i], loader.bitangents[i + 1], loader.bitangents[i + 2]);
    const glm::vec3 normal(loader.normals[i], loader.normals[i + 1], loader.normals[i + 2]);

    EXPECT_NEAR(glm::length(tangent), 1.0f, 1e-4f);
    EXPECT_NEAR(glm::length(bitangent), 1.0f, 1e-4f);
    EXPECT_NEAR(glm::dot(tangent, normal), 0.0f, 1e-4f);
  };
};

TEST(MeshLoaderLoadModel, FileWithoutVertexColorsLeavesColorsEmpty) {
  TempFile file("colors.obj", triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  EXPECT_TRUE(loader.colors.empty());
};

TEST(MeshLoaderLoadModel, MissingNormalsFallBackToUp) {
  TempFile file("no_normals.obj", bare_triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  expectNear(loader.normals, {0.0f, 1.0f, 0.0f,
                              0.0f, 1.0f, 0.0f,
                              0.0f, 1.0f, 0.0f});
};

TEST(MeshLoaderLoadModel, MissingUVsLeaveUVsAndTangentsEmpty) {
  TempFile file("no_uvs.obj", bare_triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  EXPECT_TRUE(loader.uvs.empty());
  EXPECT_TRUE(loader.tangents.empty());
  EXPECT_TRUE(loader.bitangents.empty());
};

TEST(MeshLoaderLoadModel, TriangulatesQuads) {
  TempFile file("quad.obj", quad_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  EXPECT_EQ(loader.vertices.size(), 16u);
  ASSERT_EQ(loader.indices.size(), 6u);

  for(unsigned int index : loader.indices)
    EXPECT_LT(index, loader.vertices.size() / 4);
};

TEST(MeshLoaderLoadModel, AttributeCountsStayConsistent) {
  TempFile file("counts.obj", triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  const size_t vertex_count = loader.vertices.size() / 4;

  EXPECT_EQ(loader.normals.size(), vertex_count * 3);
  EXPECT_EQ(loader.uvs.size(), vertex_count * 2);
  EXPECT_EQ(loader.tangents.size(), vertex_count * 3);
  EXPECT_EQ(loader.bitangents.size(), vertex_count * 3);
};

TEST(MeshLoaderLoadModel, OnlyFirstMeshIsLoaded) {
  TempFile file("two_objects.obj", two_objects_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  // documents the current behavior: scene->mMeshes[0] only
  EXPECT_EQ(loader.vertices.size(), 12u);
  EXPECT_EQ(loader.indices.size(), 3u);
};

TEST(MeshLoaderLoadModel, SecondLoadReplacesFirst) {
  TempFile first("replace_first.obj", triangle_obj);
  TempFile second("replace_second.obj", quad_obj);

  CW::MeshLoader loader;
  loader.LoadModel(first.path.string());
  loader.LoadModel(second.path.string());

  EXPECT_EQ(loader.vertices.size(), 16u);
  EXPECT_EQ(loader.indices.size(), 6u);
  EXPECT_TRUE(loader.uvs.empty());
};

TEST(MeshLoaderLoadModel, MissingFileLoadsNothing) {
  const std::filesystem::path missing = std::filesystem::temp_directory_path() / "cw_mesh_loader_missing.obj";

  CW::MeshLoader loader;
  loader.LoadModel(missing.string());

  EXPECT_TRUE(loader.vertices.empty());
  EXPECT_TRUE(loader.indices.empty());
};

TEST(MeshLoaderLoadModel, EmptyFileLoadsNothing) {
  TempFile file("empty.obj", "");

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  EXPECT_TRUE(loader.vertices.empty());
  EXPECT_TRUE(loader.indices.empty());
};

TEST(MeshLoaderLoadModel, FailedLoadKeepsPreviousData) {
  TempFile file("keep.obj", triangle_obj);
  const std::filesystem::path missing = std::filesystem::temp_directory_path() / "cw_mesh_loader_missing.obj";

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());
  loader.LoadModel(missing.string());

  EXPECT_EQ(loader.vertices.size(), 12u);
  EXPECT_EQ(loader.indices.size(), 3u);
};

TEST(MeshLoaderLoadModel, FailedLoadPrintsThePath) {
  const std::filesystem::path missing = std::filesystem::temp_directory_path() / "cw_mesh_loader_missing.obj";

  CW::MeshLoader loader;

  testing::internal::CaptureStdout();
  loader.LoadModel(missing.string());
  std::fflush(stdout);
  const std::string output = testing::internal::GetCapturedStdout();

  EXPECT_THAT(output, ::testing::HasSubstr(missing.string()));
};



// =============================
// ========= Material ==========
// =============================
TEST(MeshLoaderMaterial, ReadsDiffuseAndEmissiveColor) {
  TempFile mtl("colors.mtl", "newmtl test\nKd 0.25 0.5 0.75\nKe 0.1 0.2 0.3\n");
  TempFile obj("colors_material.obj", triangleWithMaterial(mtl.path.filename().string()));

  CW::MeshLoader loader;
  loader.LoadModel(obj.path.string());

  EXPECT_NEAR(loader.material.albedo.x, 0.25f, 1e-5f);
  EXPECT_NEAR(loader.material.albedo.y, 0.5f, 1e-5f);
  EXPECT_NEAR(loader.material.albedo.z, 0.75f, 1e-5f);

  EXPECT_NEAR(loader.material.emission_color.x, 0.1f, 1e-5f);
  EXPECT_NEAR(loader.material.emission_color.y, 0.2f, 1e-5f);
  EXPECT_NEAR(loader.material.emission_color.z, 0.3f, 1e-5f);
};

TEST(MeshLoaderMaterial, ReadsRoughnessAndMetallic) {
  // needs an assimp version whose MTL importer understands Pr and Pm (5.1+)
  TempFile mtl("pbr.mtl", "newmtl test\nKd 1 1 1\nPr 0.4\nPm 0.6\n");
  TempFile obj("pbr_material.obj", triangleWithMaterial(mtl.path.filename().string()));

  CW::MeshLoader loader;
  loader.LoadModel(obj.path.string());

  EXPECT_NEAR(loader.material.roughness, 0.4f, 1e-5f);
  EXPECT_NEAR(loader.material.metallic, 0.6f, 1e-5f);
};

TEST(MeshLoaderMaterial, AmbientOcclusionIsAlwaysOne) {
  TempFile mtl("ao.mtl", "newmtl test\nKd 0.2 0.2 0.2\n");
  TempFile obj("ao_material.obj", triangleWithMaterial(mtl.path.filename().string()));

  CW::MeshLoader loader;
  loader.LoadModel(obj.path.string());

  EXPECT_EQ(loader.material.ambient_occlusion, 1.0f);
};

TEST(MeshLoaderMaterial, LoadedDefaultsMatchPBRMaterialDefaults) {
  TempFile file("default_material.obj", bare_triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());

  const CW::PBRMaterial defaults;

  EXPECT_EQ(loader.material.roughness, defaults.roughness);
  EXPECT_EQ(loader.material.metallic, defaults.metallic);
  EXPECT_EQ(loader.material.ambient_occlusion, defaults.ambient_occlusion);
  EXPECT_EQ(loader.material.emission_color, defaults.emission_color);
  EXPECT_EQ(loader.material.emission_strength, defaults.emission_strength);
};

TEST(MeshLoaderExtractMaterial, NullSceneOrMeshKeepsMaterial) {
  CW::MeshLoader loader;
  loader.material.roughness = 0.123f;

  loader.extractMaterial(nullptr, nullptr);

  EXPECT_EQ(loader.material.roughness, 0.123f);
};



// =============================
// ========== Clear ============
// =============================
TEST(MeshLoaderClear, EmptiesEveryBufferAndResetsMaterial) {
  TempFile mtl("clear.mtl", "newmtl test\nKd 0.25 0.5 0.75\n");
  TempFile obj("clear.obj", triangleWithMaterial(mtl.path.filename().string()));

  CW::MeshLoader loader;
  loader.LoadModel(obj.path.string());

  ASSERT_FALSE(loader.vertices.empty());

  loader.clear();

  const CW::PBRMaterial defaults;

  EXPECT_TRUE(loader.vertices.empty());
  EXPECT_TRUE(loader.indices.empty());
  EXPECT_TRUE(loader.normals.empty());
  EXPECT_TRUE(loader.uvs.empty());
  EXPECT_TRUE(loader.tangents.empty());
  EXPECT_TRUE(loader.bitangents.empty());
  EXPECT_TRUE(loader.colors.empty());
  EXPECT_EQ(loader.material.albedo, defaults.albedo);
  EXPECT_EQ(loader.material.roughness, defaults.roughness);
};

TEST(MeshLoaderClear, CanBeCalledOnEmptyLoader) {
  CW::MeshLoader loader;

  EXPECT_NO_THROW(loader.clear());
  EXPECT_TRUE(loader.vertices.empty());
};

TEST(MeshLoaderClear, AllowsLoadingAfterClear) {
  TempFile file("reload.obj", triangle_obj);

  CW::MeshLoader loader;
  loader.LoadModel(file.path.string());
  loader.clear();
  loader.LoadModel(file.path.string());

  EXPECT_EQ(loader.vertices.size(), 12u);
  EXPECT_EQ(loader.indices.size(), 3u);
};
