// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include "Shader.h"



template<typename T>
inline void CW::Renderer::GPUStore::set(const std::vector<T>& data) noexcept {
  if(data.empty()) return;
  if(!is_created) create();

  glBindBuffer(GL_SHADER_STORAGE_BUFFER, SSBO);
  glBufferData(GL_SHADER_STORAGE_BUFFER, data.size() * sizeof(T), data.data(), GL_DYNAMIC_COPY);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

  data_size = data.size() * sizeof(T);
};



template<typename T>
inline void CW::Renderer::GPUStore::get(std::vector<T>& data) noexcept {
  if(!is_created) return;

  data.resize(data_size / sizeof(T));

  glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, SSBO);
  glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, data_size, data.data());
  glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
};