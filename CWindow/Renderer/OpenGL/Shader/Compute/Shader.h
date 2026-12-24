// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#pragma once 

#include "glad/glad.h"
#include "GLFW/glfw3.h"
#include "glm/glm.hpp"

#include <string>
#include <cmath> 

#include "../SSBO/Shader.h"



namespace CW::Renderer{
class ComputeShader{
private:
  GLuint compiledShader = 0;
  std::string compute_shader = "";
  
  bool is_compiled = false;
  unsigned int data_size = 0;

public:
  ComputeShader(const std::string& compute_shader) noexcept;
  ~ComputeShader() noexcept;

  void compile() noexcept;
  void destroy() noexcept;

  void run(std::vector<CW::Renderer::GPUStore>& data, unsigned int x, unsigned int y = 1, unsigned int z = 1) noexcept;
};
};



#include "Shader.hpp"
