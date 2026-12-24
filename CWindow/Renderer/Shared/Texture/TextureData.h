#pragma once

#include "glad/glad.h"







namespace CW::Renderer{
struct TextureData{
  GLenum format = 0;
  int width = 0;
  int height = 0;
  int channels = 0;
  unsigned char* data = nullptr;
};
};
