// External
#include "WavefrontMTL.h"

// Custom
#include "class/Renderer.hpp"
#include "class/Shader.hpp"

#include "obj_loader.hpp"
#include "vboindexer.hpp"
#include "bmp_loader.hpp"

#define WINDOW_X 800
#define WINDOW_Y 600

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void escapeInput(GLFWwindow* window);
bool key_pressed(GLFWwindow* window, int key);

int main() {

  /*
          C-O-L-L-E-C-T   O-B-J-E-C-T
  */

  // Dir with the objects
  std::string str_objdir = "assets";
  std::string str_objname;
  std::cout << std::endl << "Enter the object\"s name to render the Radiosity algorithm:\n\n >> ";
  std::cin >> str_objname;
  // str_objname = "livro";
  std::cout << std::endl;
  std::transform(
    str_objname.begin(), str_objname.end(), str_objname.begin(), ::tolower 
  );

  std::string str_objpath = str_objdir+"/"+str_objname;
  std::string str_objname_path = str_objpath+"/"+str_objname+".obj";

  const char* file_path = str_objname_path.c_str();

  //---------------------------------------------------------------------------

  /*
          I-N-I-T-I-A-L-I-Z-A-T-I-O-N
  */

  Renderer renderer;
  renderer.startRenderer(file_path);

  return 0;
}
