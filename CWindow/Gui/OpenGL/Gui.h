#pragma once
#include "../../Macro.h"

#include "../Shared/GuiWindow/GuiWindow.h"
#include "../Interface/iGui.h"
#include "../../Renderer/OpenGL/Renderer.h"

#include "imgui.h"
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <functional>
#include <string>
#include <unordered_map>

namespace CW::Gui {
class Gui : public iGui {
private:
  CW::Renderer::iRenderer *renderer;
  std::function<void(std::function<void()> render_windows)> workspace;
  std::unordered_map<std::string, CW::Gui::GuiWindow> windows;

public:
  Gui(CW::Renderer::iRenderer *renderer, std::function<void(ImGuiIO& io)> style = [](ImGuiIO& io){});
  ~Gui();

public:
  Gui(const Gui& second) = delete;
  Gui& operator=(const Gui& second) = delete;
  Gui(Gui&& second) = delete;
  Gui& operator=(Gui&& second) = delete;
    
public:
  void setDefaultDockingWorkspace() noexcept override;
  void setWorkspace(std::function<void(std::function<void()> render_windows)> new_workspace) noexcept override;

  void addWindow(const std::string& name, const CW::Gui::GuiWindow& window) noexcept override;
  void deleteWindow(const std::string& name) noexcept override;
  
  void render() const override;
};
};
