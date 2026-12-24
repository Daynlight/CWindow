#include "CWindow/Renderer/OpenGL/Renderer.h"
#include "CWindow/Gui/OpenGL/Gui.h"
#include "Shaders.h"


int main(){
  // init window and renderer
  CW::Renderer::Renderer window(true);
  window.setVsync(0);
  window.setWindowTitle("Compute Shader");
  
  
  CW::Renderer::ComputeShader compute(ComputeShader::compute);
  
  std::vector<CW::Renderer::GPUStore> data;
  data.emplace_back();
  data[0].set<float>({2, 1, 2, 3, 4, 5});
  
  compute.run(data, data.size());
  
  std::vector<float> get_data; 
  data[0].get(get_data);

  bool init = true;
  printf("[");
  for(float el : get_data){
    if(init)
      printf("%.f", el);
    else
      printf(", %.f", el);
    init = false;
  }
  printf("]\n");

  return 0;
};