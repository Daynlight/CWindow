// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include "Shader.h"



inline void CW::Renderer::ComputeShader::run(std::vector<CW::Renderer::GPUStore>& data, unsigned int x, unsigned int y, unsigned int z) noexcept {
  if(!is_compiled) compile();
    
  glUseProgram(compiledShader);
  for(unsigned int i = 0; i < data.size(); i++) data[i].bind(i);
  glDispatchCompute(x, y, z);
  
  data_size = data.size();
};
