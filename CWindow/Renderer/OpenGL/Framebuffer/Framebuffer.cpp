#include "Framebuffer.h"



CW::Renderer::Framebuffer::Framebuffer(){};



CW::Renderer::Framebuffer::Framebuffer(int width, int height) : width(width), height(height) {
  rescale(width, height);
};



CW::Renderer::Framebuffer::~Framebuffer() {
  destroy(); 
};


CW::Renderer::Framebuffer::Framebuffer(Framebuffer&& second) noexcept
  : fboID(second.fboID),
    colorTextureID(second.colorTextureID),
    depthTextureID(second.depthTextureID),
    width(second.width),
    height(second.height) {
  second.fboID = 0;
  second.colorTextureID = 0;
  second.depthTextureID = 0;
  second.width = 0;
  second.height = 0;
};



CW::Renderer::Framebuffer& CW::Renderer::Framebuffer::operator=(Framebuffer&& second) noexcept {
  if(this == &second) return *this;

  destroy();

  fboID = second.fboID;
  colorTextureID = second.colorTextureID;
  depthTextureID = second.depthTextureID;
  width = second.width;
  height = second.height;

  second.fboID = 0;
  second.colorTextureID = 0;
  second.depthTextureID = 0;
  second.width = 0;
  second.height = 0;

  return *this;
};



void CW::Renderer::Framebuffer::destroy() noexcept {
  if(fboID != 0){
    glDeleteFramebuffers(1, &fboID);
    glDeleteTextures(1, &colorTextureID);
    glDeleteTextures(1, &depthTextureID);
  };

  fboID = 0;
  colorTextureID = 0;
  depthTextureID = 0;
};



void CW::Renderer::Framebuffer::rescale(int w, int h) {
  this->width = w;
  this->height = h;

  if (fboID != 0) {
    glDeleteFramebuffers(1, &fboID);
    glDeleteTextures(1, &colorTextureID);
    glDeleteTextures(1, &depthTextureID);
  };

  glGenFramebuffers(1, &fboID);
  glBindFramebuffer(GL_FRAMEBUFFER, fboID);

  glGenTextures(1, &colorTextureID);
  glBindTexture(GL_TEXTURE_2D, colorTextureID);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTextureID, 0);

  glGenTextures(1, &depthTextureID);
  glBindTexture(GL_TEXTURE_2D, depthTextureID);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTextureID, 0);

  glBindTexture(GL_TEXTURE_2D, 0);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
};



void CW::Renderer::Framebuffer::bind() const {
  glBindFramebuffer(GL_FRAMEBUFFER, fboID);
  glViewport(0, 0, width, height);
};



void CW::Renderer::Framebuffer::unbind() const {
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
};



void CW::Renderer::Framebuffer::blitToScreen(int screenWidth, int screenHeight) const {
  glBindFramebuffer(GL_READ_FRAMEBUFFER, fboID);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0); 

  glBlitFramebuffer(
    0, 0, this->width, this->height,
    0, 0, screenWidth, screenHeight,
    GL_COLOR_BUFFER_BIT,
    GL_LINEAR
  );

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
};
