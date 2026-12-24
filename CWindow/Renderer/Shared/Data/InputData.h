#pragma once
#include <string>
#include <chrono>
#include <unordered_map>

namespace CW::Renderer{
struct InputData{
  int mouse_x = 0;
  int mouse_y = 0;
  
  int mouse_scroll_x = 0;
  int mouse_scroll_y = 0;
  
  bool scroll_is_down = false;
  bool left_mouse_button_is_down = false;
  bool right_mouse_button_is_down = false;
  
  bool back_mouse_button_is_down = false;
  bool forward_mouse_button_is_down = false;
  
  bool is_pad_present = false;
  float pad_move_x = 0.0f;
  float pad_move_y = 0.0f;
  float pad_view_x = 0.0f;
  float pad_view_y = 0.0f;
  
  bool pad_move_down = false;
  bool pad_view_down = false;
  
  float pad_rt = 0.0f;
  float pad_lt = 0.0f;
  bool pad_rb = false;
  bool pad_lb = false;
  
  bool pad_x = false;
  bool pad_a = false;
  bool pad_b = false;
  bool pad_y = false;
  
  bool pad_d_left = false;
  bool pad_d_right = false;
  bool pad_d_up = false;
  bool pad_d_down = false;
  
  bool pad_guide = false;
  bool pad_share = false;
  bool pad_menu = false;
  
  std::unordered_map<std::string, bool> keys_down;
  bool is_key_down(const std::string& key) const {
    auto it = keys_down.find(key);
    return it != keys_down.end() && it->second;
  };

  std::unordered_map<std::string, std::string> keyboard_binds;
  bool is_keyboard_bind_down(const std::string& bind) const {
    auto it = keyboard_binds.find(bind);
    return it != keyboard_binds.end() && is_key_down(it->second);  
  };
};
};
