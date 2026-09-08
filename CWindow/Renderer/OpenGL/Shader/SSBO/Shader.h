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



namespace CW::Renderer{
class GPUStore{
private:
  GLuint SSBO;
  
  bool is_created = false;
  unsigned int data_size = 0;
  GLuint slot = 0;

public:
  GPUStore() noexcept;
  ~GPUStore() noexcept;
  GPUStore(const GPUStore&) = delete;
  GPUStore& operator=(const GPUStore&) = delete;

  GPUStore(GPUStore&& second) noexcept;
  GPUStore& operator=(GPUStore&& second) noexcept;

  void create() noexcept;
  void destroy() noexcept;

  template<typename T>
  void set(const std::vector<T>& data) noexcept; 

  template<typename T>
  void get(std::vector<T>& data) noexcept; 
  
  void bind(GLuint socket = 0) noexcept;
  void unbind() noexcept;
};
};







#include "Shader.hpp"