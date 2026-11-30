
// External
#include "WavefrontMTL.h"

#include "obj_loader.hpp"
#include "shader.hpp"
#include "vboindexer.hpp"
#include "bmp_loader.hpp"

int main() {

  /*
          C-O-L-L-E-C-T   O-B-J-E-C-T
  */

  // Dir with the objects
  std::string str_objdir = "assets";
  std::string str_objname;
  std::cout << "Enter the object\"s name to render the Radiosity algorithm:\n\n >> ";
  std::cin >> str_objname;
  std::cout << std::endl;
  std::transform(
    str_objname.begin(), str_objname.end(), str_objname.begin(), ::tolower 
  );

  std::string str_objpath = str_objdir+"/"+str_objname;
  std::string str_objname_path = str_objpath+"/"+str_objname+".obj";

  const char* file_path = str_objname_path.c_str();

  //---------------------------------------------------------------------------

  // Init GLEW
  if(!glfwInit()) {
    fprintf(stderr, "Failed to initialize GLFW.\n");
    return -1;
  }

  glfwWindowHint(GLFW_SAMPLES, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow* window;
  window = glfwCreateWindow(1024, 768, file_path, NULL, NULL);

  if(window == NULL) {
    fprintf(stderr,
      "Failed to open GLFW window. If you have an Intel GPU, they are not 3.3 compatible. Try the 2.1 version of the tutorials.\n"
    );
    glfwTerminate();
    return -1;
  }

  glfwMakeContextCurrent(window);

  glewExperimental = true;
  if (glewInit() != GLEW_OK) {
    fprintf(stderr, "Failed to initialize GLEW\n");
    glfwTerminate();
    return -1;
  }

  glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);

  // Background color
  glClearColor(0.0, 0.0, 0.0, 1.0); // black

  /*
          V-B-O / V-A-O   I-N-D-E-X-I-N-G
  */

  // Indexing VBO with VAO

  GLuint VertexArrayID;
  glGenVertexArrays(1, &VertexArrayID);
  glBindVertexArray(VertexArrayID);

  // Importing object
  std::vector<glm::vec3> vertices;
  std::vector<glm::vec2> uvs;
  std::vector<glm::vec3> normals;
  std::vector<std::string> str_materials;
  if (!loadOBJ(file_path, vertices, uvs, normals, str_materials) || vertices.empty()) {
    fprintf(stderr, "Failed to load %s (run ./bin/run from the project root).\n", file_path);
    glfwTerminate();
    return -1;
  }
  std::vector<unsigned short> indices;
  std::vector<glm::vec3> indexed_vertices;
  std::vector<glm::vec2> indexed_uvs;
  std::vector<glm::vec3> indexed_normals;
  indexVBO(
    vertices, uvs, normals,
    indices, indexed_vertices, indexed_uvs, indexed_normals
  );

  // VERIFICAR
std::unordered_map<std::string, std::vector<unsigned short>> material_indices;

for(size_t i = 0; i < str_materials.size(); i++) {
  material_indices[str_materials[i]].push_back(indices[i * 3]);
  material_indices[str_materials[i]].push_back(indices[i * 3 + 1]);
  material_indices[str_materials[i]].push_back(indices[i * 3 + 2]);
}
std::vector<unsigned short> sorted_indices;
std::unordered_map<std::string, size_t> material_offsets;

for(const auto& material : material_indices) {
  material_offsets[material.first] = sorted_indices.size();
  sorted_indices.insert(
    sorted_indices.end(),
    material.second.begin(),
    material.second.end()
  );
}
  // VERIFICAR

  for(size_t i = 0; i < 5 && i < indexed_uvs.size(); i++) {
    printf("UV[%zu]: %f, %f\n",
      i,
      indexed_uvs[i].x,
      indexed_uvs[i].y
    );
  }

  printf("Vertices: %zu -> %zu (indexed), %zu indices\n",
    vertices.size(), indexed_vertices.size(), indices.size());

  // Main vertex buffers
  GLuint vertexbuffer;
  glGenBuffers(1, &vertexbuffer);
  glBindBuffer(GL_ARRAY_BUFFER, vertexbuffer);
  glBufferData(
    GL_ARRAY_BUFFER,
    indexed_vertices.size() * sizeof(glm::vec3),
    &indexed_vertices[0],
    GL_STATIC_DRAW);

  // Vertex normal bufefrs
  GLuint normalbuffer;
  glGenBuffers(1, &normalbuffer);
  glBindBuffer(GL_ARRAY_BUFFER, normalbuffer);
  glBufferData(
    GL_ARRAY_BUFFER,
    indexed_normals.size() * sizeof(glm::vec3),
    &indexed_normals[0],
    GL_STATIC_DRAW
  );

  // Generate a buffer for the indices (once, not inside the loop)
  GLuint elementbuffer;
  glGenBuffers(1, &elementbuffer);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementbuffer);
  glBufferData(
    GL_ELEMENT_ARRAY_BUFFER,
    sorted_indices.size() * sizeof(unsigned short),
    sorted_indices.data(),
    GL_STATIC_DRAW
  );

  //---------------------------------------------------------------------------

  /*
          S-H-A-D-E-R-S
  */

  GLuint programID = LoadShaders(
    "shader/SimpleVertexShader.vertexshader",
    "shader/SimpleFragmentShader.fragmentshader"
 );
  if (programID == 0) {
    fprintf(stderr, "Failed to load shaders.\n");
    glfwTerminate();
    return -1;
  }

  // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); // View the wireframe
  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // View the textures

  //---------------------------------------------------------------------------

  /*
          M-O-D-E-L / V-I-E-W / P-R-O-J-E-C-T-I-O-N
  */

  // Set of vertices from the original object. The origin is relative to the
  // object's center (Model Space)
  glm::mat4 Model = glm::mat4(1.0f);

  // The camera's position.
  glm::mat4 View = glm::lookAt(
    // the position of your camera, in world space
    glm::vec3(0.3, 0.3, 0.3),
    // where you want to look at, in world space
    glm::vec3(0, 0, 0),
    // Direct: (0,1,0); Upside-down: (0,-1,0)
    glm::vec3(0, 1, 0)
  );

    glm::mat4 Projection = glm::perspective(
    // FOV: Vertical Field of View, in radians.
    glm::radians(45.0f),
    // Aspect Ratio.
    1024.0f / 768.0f,
    // Near clipping plane. Keep as big as possible, or you'll get precision issues.
    0.1f,
    // Far clipping plane. Keep as little as possible.
    100.0f);

  // The multiplication for ModelViewProjection occurs on the oposite sequence
  // from the one below, that's why it's called M -> V -> P. It's a
  // transformation to define the camera's behavior.
  glm::mat4 MVP = Projection * View * Model;

  GLuint MatrixID = glGetUniformLocation(programID, "MVP");

  //---------------------------------------------------------------------------

  // Apply Z-Buffer
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);

  /*
          T-E-X-T-U-R-E-S
  */

  GLuint TextureID = glGetUniformLocation(
    programID,
    "myTextureSampler"
  );

  GLuint uvbuffer;            
  glGenBuffers(1, &uvbuffer);           
  glBindBuffer(GL_ARRAY_BUFFER, uvbuffer);
  glBufferData(
    GL_ARRAY_BUFFER,
    indexed_uvs.size() * sizeof(glm::vec2),
    &indexed_uvs[0],
    GL_STATIC_DRAW
  );

  // List every texture in assets/<NAME>/textura/
  std::string txtrpath = str_objpath+"/"+"textura"+"/";
  std::vector<std::string> txtrpaths;
  for (const auto& entry : fs::directory_iterator(txtrpath)) {
    if (entry.is_regular_file() && entry.path().extension() == ".bmp") {
      txtrpaths.push_back(entry.path().string());
    }
  }

  // Using the MTL parser from Stefan Falk Johnsen (WavefrontMTL.h)
  mtl::Load mtl_loader;
  std::string str_mtlpath = str_objpath+"/"+str_objname+".mtl";
  if(!mtl_loader.load(str_mtlpath)) {
    std::cout
      << "Failed to load the MTL file in \""
      << str_mtlpath << "\"" << std::endl;
    return -1;
  }

  std::vector<mtl::Material>& materials = mtl_loader.materials();
  std::unordered_map<std::string, GLuint> textures;

  for(const mtl::Material& material : materials) {
    std::cout << "Material: " << material.name.value << std::endl;
    std::cout << "Texture: " << material.map_Kd.file.value << std::endl;
    
    std::string path = str_objpath+"/"+material.map_Kd.file.value;
    GLuint texture = loadBMP_custom(path.c_str());
    textures[material.name.value] = texture;
  }

  //---------------------------------------------------------------------------

  /*
          M-A-I-N   R-U-N   S-E-Q-U-E-N-C-E
  */

  do {
    // Apply Z-Buffer
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Use shaders
    glUseProgram(programID);

    // Use MVP
    glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &MVP[0][0]);

    // Attributes

    // VBO / VAO for vertices
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, vertexbuffer);
    glVertexAttribPointer(
      0,                  // vertex shader location == 0 
      3,                  // size
      GL_FLOAT,           // type
      GL_FALSE,           // normalized?
      0,                  // stride
      (void*)0            // array buffer offset
    );

    // VBO / VAO for UVs
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, uvbuffer);
    glVertexAttribPointer(
      1,                  // attribute
      2,                  // size
      GL_FLOAT,           // type
      GL_FALSE,           // normalized?
      0,                  // stride
      (void*)0            // array buffer offset
    );

    // VBO / VAO for normals
    glEnableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER, normalbuffer);
    glVertexAttribPointer(
      2,                  // attribute
      3,                  // size
      GL_FLOAT,           // type
      GL_FALSE,           // normalized?
      0,                  // stride
      (void*)0            // array buffer offset
    );

    //-------------------------------------------------------------------------

    /*
            D-R-A-W-I-N-G
    */

    // Index buffer
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementbuffer);

    // VERIFICAR
    // Draw the triangles
    for(const auto& material : material_indices) {
      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, textures.at(material.first));
      glUniform1i(TextureID, 0);

      glDrawElements(
        GL_TRIANGLES,
        material.second.size(),
        GL_UNSIGNED_SHORT,
        (void*)(material_offsets[material.first] * sizeof(unsigned short))
      );
    }
    // VERIFICAR

    //-------------------------------------------------------------------------

    glfwSwapBuffers(window);
    glfwPollEvents();

  } while(glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS &&
    glfwWindowShouldClose(window) == 0);

  // Cleaning
  glDeleteBuffers(1, &vertexbuffer);
  glDeleteBuffers(1, &normalbuffer);
  glDeleteBuffers(1, &elementbuffer);
  glDeleteProgram(programID);
  glDeleteVertexArrays(1, &VertexArrayID);
  glfwTerminate();

  return 0;
}
