// CWindow
// Copyright 2026 Daynlight
// Licensed under the GNU General.
// See LICENSE file for details.



#include "Shader.h"



CW::Renderer::GPUStore::GPUStore() noexcept
  :is_created(false) {};



CW::Renderer::GPUStore::~GPUStore() noexcept {
  destroy();
};


CW::Renderer::GPUStore::GPUStore(GPUStore&& second) noexcept
  : SSBO(second.SSBO),
    is_created(second.is_created),
    data_size(second.data_size),
    slot(second.slot) {
  second.SSBO = 0;
  second.is_created = false;
  second.data_size = 0;
  second.slot = 0;
};



CW::Renderer::GPUStore& CW::Renderer::GPUStore::operator=(GPUStore&& second) noexcept {
  if(this == &second) return *this;

  destroy();

  SSBO = second.SSBO;
  is_created = second.is_created;
  data_size = second.data_size;
  slot = second.slot;

  second.SSBO = 0;
  second.is_created = false;
  second.data_size = 0;
  second.slot = 0;

  return *this;
};



void CW::Renderer::GPUStore::create() noexcept{
  if(is_created) destroy();
  glGenBuffers(1, &SSBO);
  is_created = SSBO != 0;
};



void CW::Renderer::GPUStore::destroy() noexcept {
  if(is_created) glDeleteBuffers(1, &SSBO);

  SSBO = 0;
  is_created = false;
  data_size = 0;
  slot = 0;
};



void CW::Renderer::GPUStore::bind(GLuint socket) noexcept{
  this->slot = socket;
  glBindBufferBase(GL_SHADER_STORAGE_BUFFER, socket, SSBO);
};



void CW::Renderer::GPUStore::unbind() noexcept{
  if(is_created){
    GLint current = 0;
    glGetIntegeri_v(GL_SHADER_STORAGE_BUFFER_BINDING, slot, &current);

    if(static_cast<GLuint>(current) == SSBO)
      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, slot, 0);
  };
  
  slot = 0;
};
