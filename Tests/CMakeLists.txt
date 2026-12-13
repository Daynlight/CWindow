# CWindow
# Copyright 2026 Daynlight
# Licensed under the GNU General.
# See LICENSE file for details.



cmake_minimum_required(VERSION 3.15)

find_package(GTest REQUIRED CONFIG)

set(tests_src
  Unit/Renderer/Shared/Mesh/MeshDataRecordTests.cpp
  Unit/Renderer/Shared/Mesh/MeshDataTests.cpp
  Unit/Renderer/Shared/Uniform/UniformDataRecord.cpp
  Unit/Renderer/Shared/Uniform/UniformData.cpp
  Unit/Renderer/Shared/Texture/TextureTests.cpp
  Unit/Renderer/OpenGL/RendererContext.cpp
  Unit/Renderer/OpenGL/Mesh/MeshTests.cpp
  Unit/Renderer/OpenGL/Shader/Compute/ComputeShaderTests.cpp
  Unit/Renderer/OpenGL/Shader/SSBO/SSBOShaderTests.cpp
  Unit/Renderer/OpenGL/Shader/Shader/ShaderTests.cpp
  Unit/Renderer/OpenGL/Texture/TextureTests.cpp
  Unit/Renderer/OpenGL/Uniform/UniformTests.cpp
  Unit/Renderer/OpenGL/FrameBuffer/FrameBufferTests.cpp
)

add_executable(unit_tests ${tests_src})


target_link_libraries(unit_tests PRIVATE 
  CWindow::CWindow
  GTest::gtest
  GTest::gtest_main
)


include(GoogleTest)
gtest_discover_tests(unit_tests)
