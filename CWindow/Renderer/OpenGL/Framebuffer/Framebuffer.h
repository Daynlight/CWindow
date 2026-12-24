#pragma once
#include "glad/glad.h"
#include <iostream>



namespace CW::Renderer {
class Framebuffer {
private:
  GLuint fboID = 0;
  GLuint colorTextureID = 0;
  GLuint depthTextureID = 0;
  int width = 0;
  int height = 0;

private:
  void destroy() noexcept;

public:
  Framebuffer();
  Framebuffer(int width, int height);
  ~Framebuffer();
  Framebuffer(const Framebuffer&) = delete;
  Framebuffer& operator=(const Framebuffer&) = delete;
  Framebuffer(Framebuffer&& second) noexcept;
  Framebuffer& operator=(Framebuffer&& second) noexcept;

  void rescale(int width, int height);
  
  void bind() const;
  void unbind() const;

  void blitToScreen(int screenWidth, int screenHeight) const;

  GLuint getColorTexture() const { return colorTextureID; }
  GLuint getDepthTexture() const { return depthTextureID; }
};
};
