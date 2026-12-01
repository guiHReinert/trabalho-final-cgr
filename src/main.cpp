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

  Renderer renderer;

  /*
          C-O-L-L-E-C-T   O-B-J-E-C-T
  */

  // Dir with the objects
  std::string str_objdir = "assets";
  std::string str_objname;
  // std::cout << std::endl << "Enter the object\"s name to render the Radiosity algorithm:\n\n >> ";
  // std::cin >> str_objname;
  str_objname = "livro";
  std::cout << std::endl;
  std::transform(
    str_objname.begin(), str_objname.end(), str_objname.begin(), ::tolower 
  );

  std::string str_objpath = str_objdir+"/"+str_objname;
  std::string str_objname_path = str_objpath+"/"+str_objname+".obj";

  const char* file_path = str_objname_path.c_str();

  //---------------------------------------------------------------------------

  /*
          I-N-I-T-I-A-T-I-O-N
  */

  // Init GLFW
  if(!glfwInit()) {
    std::cout << "Failed to initialize GLFW" << std::endl;
    return -1;
  }

  glfwWindowHint(GLFW_SAMPLES, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow* window;
  window = glfwCreateWindow(WINDOW_X, WINDOW_Y, file_path, NULL, NULL);

  if(window == NULL) {
    std::cout
      << "Failed to open GLFW window. If you have an Intel GPU, they are not 3.3 compatible. Try the 2.1 version of the tutorials.\n"
      << std::endl;
    glfwTerminate();
    return -1;
  }
  glfwMakeContextCurrent(window);
  glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);

  // Init GLAD
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cout << "Failed to initialize GLAD" << std::endl;
    glfwTerminate();
    return -1;
  }
  glViewport(0, 0, WINDOW_X, WINDOW_Y);

  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);  

  /*
          V-B-O   I-N-D-E-X-I-N-G
  */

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

  // Indexing VBO
  std::vector<unsigned short> indices;
  std::vector<glm::vec3> indexed_vertices;
  std::vector<glm::vec2> indexed_uvs;
  std::vector<glm::vec3> indexed_normals;
  indexVBO(
    vertices, uvs, normals,
    indices, indexed_vertices, indexed_uvs, indexed_normals
  );

  // Indexing material vertices
  std::unordered_map<std::string,std::vector<unsigned short>> material_indices;
  for(size_t i = 0; i < str_materials.size(); i++) { // Per triangle
    material_indices[str_materials[i]].push_back(indices[i*3]);
    material_indices[str_materials[i]].push_back(indices[i*3+1]);
    material_indices[str_materials[i]].push_back(indices[i*3+2]);
  }

  std::vector<unsigned short> sorted_indices;
  std::unordered_map<std::string,size_t> material_offsets;
  for(const auto& material : material_indices) {
    material_offsets[material.first] = sorted_indices.size();
    sorted_indices.insert(
      sorted_indices.end(),
      material.second.begin(),
      material.second.end()
    );
  }

  std::cout
    << "Vertices: " << vertices.size()
    << " (indexed: " << indexed_vertices.size()
    << "); " << indices.size()
    << " indices." << std::endl;

  // --------------------------------------------------------------------------

  /*
          V-A-O   I-N-D-E-X-I-N-G
  */

  // Vertex buffers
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

  GLuint uvbuffer;            
  glGenBuffers(1, &uvbuffer);           
  glBindBuffer(GL_ARRAY_BUFFER, uvbuffer);
  glBufferData(
    GL_ARRAY_BUFFER,
    indexed_uvs.size() * sizeof(glm::vec2),
    &indexed_uvs[0],
    GL_STATIC_DRAW
  );

  // -------------------------------------------------------------------------

  /*
          V-A-O   A-T-T-R-I-B-U-T-E-S
  */

  glBindVertexArray(VertexArrayID);

  // VBO for vertex positions
  glEnableVertexAttribArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, vertexbuffer);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

  // VBO for UVs
  glEnableVertexAttribArray(1);
  glBindBuffer(GL_ARRAY_BUFFER, uvbuffer);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

  // VBO for normals
  glEnableVertexAttribArray(2);
  glBindBuffer(GL_ARRAY_BUFFER, normalbuffer);
  glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

  // EBO
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementbuffer);


  // --------------------------------------------------------------------------

  /*
          R-A-D-I-O-S-I-T-Y   I-N-D-E-X-I-N-G
  */

  // Creating the radiosity vertices
  std::vector<RadiosityVertex> radiosity_vertices;
  unsigned int triangle_id = 1;

  for(size_t i=0; i<indices.size(); i+=3) {
    
    // Generate RGB ID
    float redValue            = triangle_id % 256;
    int   greenRemainingValue = triangle_id / 256;
    float greenValue          = greenRemainingValue % 256;
    int   blueRemainingValue  = greenRemainingValue / 256;
    float blueValue           = blueRemainingValue % 256;
    glm::vec3 id(redValue/255.0f, greenValue/255.0f, blueValue/255.0f);

    // Get the three vertices of the triangle
    for(size_t j=0; j<3; j++) {
      unsigned short index = indices[i + j];

      RadiosityVertex vertex;
      vertex.position = indexed_vertices[index];
      vertex.normal   = indexed_normals[index];
      vertex.uv       = indexed_uvs[index];
      vertex.rgbID    = id;

      radiosity_vertices.push_back(vertex);
    }
    // Every triangle has a unique ID
    triangle_id += 10;
  }

  // Group radiosity vertices by material
  std::unordered_map<std::string, std::vector<RadiosityVertex>>
    material_radiosity_vertices;

  for(size_t i = 0; i < str_materials.size(); i++) {
    for(size_t j = 0; j < 3; j++) {
      material_radiosity_vertices[str_materials[i]].push_back(
        radiosity_vertices[i * 3 + j]
      );
    }
  }

  // Consolidate material vertices
  std::vector<RadiosityVertex> sorted_radiosity_vertices;

  std::unordered_map<std::string, std::pair<GLint, GLsizei>>
    material_draw_ranges;

  for(const auto& material : material_radiosity_vertices) {
    GLint first = sorted_radiosity_vertices.size();
    GLsizei count = material.second.size();

    material_draw_ranges[material.first] = {first, count};

    sorted_radiosity_vertices.insert(
      sorted_radiosity_vertices.end(),
      material.second.begin(),
      material.second.end()
    );
  }

  // Indexing the radiosity vertices

  GLuint radiosity_vbo;
  glGenBuffers(1, &radiosity_vbo);

  GLuint radiosity_vao;
  glGenVertexArrays(1, &radiosity_vao);
  glBindVertexArray(radiosity_vao);

  glBindBuffer(GL_ARRAY_BUFFER, radiosity_vbo);
  glBufferData(
    GL_ARRAY_BUFFER,
    sorted_radiosity_vertices.size() * sizeof(RadiosityVertex),
    sorted_radiosity_vertices.data(),
    GL_STATIC_DRAW
  );

  // Vertex attributes

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(
    0, 3, GL_FLOAT, GL_FALSE,
    sizeof(RadiosityVertex),
    (void*)offsetof(RadiosityVertex, position)
  );

  glEnableVertexAttribArray(1);
  glVertexAttribPointer(
    1, 3, GL_FLOAT, GL_FALSE,
    sizeof(RadiosityVertex),
    (void*)offsetof(RadiosityVertex, normal)
  );

  glEnableVertexAttribArray(2);
  glVertexAttribPointer(
    2, 2, GL_FLOAT, GL_FALSE,
    sizeof(RadiosityVertex),
    (void*)offsetof(RadiosityVertex, uv)
  );

  glEnableVertexAttribArray(3);
  glVertexAttribPointer(
    3, 3, GL_FLOAT, GL_FALSE,
    sizeof(RadiosityVertex),
    (void*)offsetof(RadiosityVertex, rgbID)
  );

  glBindVertexArray(0);

  // --------------------------------------------------------------------------

  /*
          R-A-D-I-O-S-I-T-Y   F-R-A-M-E-B-U-F-F-E-R
  */

  // Create framebuffer
  GLuint radiosity_fbo;
  glGenFramebuffers(1, &radiosity_fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, radiosity_fbo);

  // Create textures for the framebuffer
  GLuint radiosity_textures[4];
  glGenTextures(4, radiosity_textures);

  for(int i=0; i<4; i++) {
    glBindTexture(GL_TEXTURE_2D, radiosity_textures[i]);

    glTexImage2D(
      GL_TEXTURE_2D,
      0,
      GL_RGB32F,
      RADIOSITY_TEXTURE_SIZE,
      RADIOSITY_TEXTURE_SIZE,
      0,
      GL_RGB,
      GL_FLOAT,
      nullptr
    );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glFramebufferTexture2D(
      GL_FRAMEBUFFER,
      GL_COLOR_ATTACHMENT0 + i,
      GL_TEXTURE_2D,
      radiosity_textures[i],
      0
    );
  }

  // Configure framebuffer outputs
  GLuint attachments[4] = {
    GL_COLOR_ATTACHMENT0,
    GL_COLOR_ATTACHMENT1,
    GL_COLOR_ATTACHMENT2,
    GL_COLOR_ATTACHMENT3
  };
  glDrawBuffers(4, attachments);

  // Depthbuffer
  GLuint radiosity_depthbuffer;
  glGenRenderbuffers(1, &radiosity_depthbuffer);
  glBindRenderbuffer(GL_RENDERBUFFER, radiosity_depthbuffer);
  glRenderbufferStorage(
    GL_RENDERBUFFER,
    GL_DEPTH_COMPONENT,
    RADIOSITY_TEXTURE_SIZE,
    RADIOSITY_TEXTURE_SIZE
  );
  glFramebufferRenderbuffer(
    GL_FRAMEBUFFER,
    GL_DEPTH_ATTACHMENT,
    GL_RENDERBUFFER,
    radiosity_depthbuffer
  );

  // Verify framebuffer
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::cout << "Radiosity framebuffer is not complete!" << std::endl;
    return -1;
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

   /*
          R-A-D-I-O-S-I-T-Y   P-R-E-P-R-O-C-E-S-S-I-N-G
  */

  std::vector<GLfloat> worldspacePositionDataBuffer(
    RADIOSITY_TEXTURE_SIZE * RADIOSITY_TEXTURE_SIZE * 3,
    0.0f
  );
  std::vector<GLfloat> normal_vector_data_buffer(
    RADIOSITY_TEXTURE_SIZE * RADIOSITY_TEXTURE_SIZE * 3,
    0.0f
  );
  std::vector<GLfloat> id_data_buffer(
    RADIOSITY_TEXTURE_SIZE * RADIOSITY_TEXTURE_SIZE * 3,
    0.0f
  );
  std::vector<GLfloat> uv_data_buffer(
    RADIOSITY_TEXTURE_SIZE * RADIOSITY_TEXTURE_SIZE * 3,
    0.0f
  );

  // Store radiosity data per material
  std::unordered_map<std::string, std::vector<GLfloat>>
    material_position_data;
  std::unordered_map<std::string, std::vector<GLfloat>>
    material_normal_data;
  std::unordered_map<std::string, std::vector<GLfloat>>
    material_id_data;
  std::unordered_map<std::string, std::vector<GLfloat>>
    material_uv_data;

  Shader preprocess_shader(
    "shader/Preprocess.vs",
    "shader/Preprocess.fs"
  );

  glBindFramebuffer(GL_FRAMEBUFFER, radiosity_fbo);

  glViewport(
    0,
    0,
    RADIOSITY_TEXTURE_SIZE,
    RADIOSITY_TEXTURE_SIZE
  );

  preprocess_shader.useProgram();

  glm::mat4 radiosity_model = glm::mat4(1.0f);
  preprocess_shader.setUniformMat4("model", radiosity_model);

  glBindVertexArray(radiosity_vao);

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);

  // Preprocess each material separately
  for(const auto& material : material_draw_ranges) {

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glDrawArrays(
      GL_TRIANGLES,
      material.second.first,
      material.second.second
    );

    // Read worldspace positions
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(
      0, 0,
      RADIOSITY_TEXTURE_SIZE,
      RADIOSITY_TEXTURE_SIZE,
      GL_RGB,
      GL_FLOAT,
      worldspacePositionDataBuffer.data()
    );

    // Read worldspace normals
    glReadBuffer(GL_COLOR_ATTACHMENT1);
    glReadPixels(
      0, 0,
      RADIOSITY_TEXTURE_SIZE,
      RADIOSITY_TEXTURE_SIZE,
      GL_RGB,
      GL_FLOAT,
      normal_vector_data_buffer.data()
    );

    // Read triangle IDs
    glReadBuffer(GL_COLOR_ATTACHMENT2);
    glReadPixels(
      0, 0,
      RADIOSITY_TEXTURE_SIZE,
      RADIOSITY_TEXTURE_SIZE,
      GL_RGB,
      GL_FLOAT,
      id_data_buffer.data()
    );

    // Read UV coordinates
    glReadBuffer(GL_COLOR_ATTACHMENT3);
    glReadPixels(
      0, 0,
      RADIOSITY_TEXTURE_SIZE,
      RADIOSITY_TEXTURE_SIZE,
      GL_RGB,
      GL_FLOAT,
      uv_data_buffer.data()
    );

    // Store data for the current material
    material_position_data[material.first] = worldspacePositionDataBuffer;
    material_normal_data[material.first] = normal_vector_data_buffer;
    material_id_data[material.first] = id_data_buffer;
    material_uv_data[material.first] = uv_data_buffer;
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glBindVertexArray(0);

  glViewport(0, 0, WINDOW_X, WINDOW_Y);

  //---------------------------------------------------------------------------

  // Apply Z-Buffer
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);

  /*
          O-B-J-E-C-T   T-E-X-T-U-R-E-S
  */

  Shader geometry_shader(
    "shader/SimpleVertexShader.vs",
    "shader/SimpleFragmentShader.fs"
  );

  GLuint TextureID = glGetUniformLocation(geometry_shader.ID, "myTextureSampler");

  // List every texture in assets/<NAME>/textures/
  // std::string txtrpath = str_objpath+"/"+"textures"+"/";
  // std::vector<std::string> txtrpaths;
  // for (const auto& entry : fs::directory_iterator(txtrpath)) {
  //   if (entry.is_regular_file() && entry.path().extension() == ".bmp") {
  //     txtrpaths.push_back(entry.path().string());
  //   }
  // }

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
    // std::cout << "Material: " << material.name.value << std::endl;
    // std::cout << "Texture: " << material.map_Kd.file.value << std::endl;
    
    std::string path = str_objpath+"/"+material.map_Kd.file.value;
    GLuint texture = loadBMP_custom(path.c_str());
    textures[material.name.value] = texture;
  }

  // Background color
  glClearColor(0.0, 0.0, 0.0, 1.0); // black
  
  //---------------------------------------------------------------------------

  /*
          R-E-N-D-E-R-I-N-G
  */

  float camera_angle_horizontal = 0.45f;
  float camera_angle_vertical = 0.6f;
  float camera_distance = 0.5f;

  bool full_wireframe = true;

  while (!glfwWindowShouldClose(window)) {
    escapeInput(window);

    // Apply Z-Buffer
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glActiveTexture(GL_TEXTURE0);

    geometry_shader.useProgram();

    /*
            M-O-D-E-L / V-I-E-W / P-R-O-J-E-C-T-I-O-N
    */

    // Model
    glm::mat4 model = glm::mat4(1.0f);
    // model = glm::rotate( model, (float)glfwGetTime() * glm::radians(50.0f),
    //   glm::vec3(0.0f, 0.0f, 1.0f)
    // );  

    // View
    glm::mat4 view = glm::mat4(1.0f);

    // Controls
    if(glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
      camera_angle_horizontal -= 0.03f;
    if(glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
      camera_angle_horizontal += 0.03f;
    if(glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
      if(glfwGetKey(window, GLFW_KEY_LEFT_SHIFT)) {
        camera_distance -= 0.03f;
      } else {
        camera_angle_vertical += 0.03f;
      }
    }
    if(glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
      if(glfwGetKey(window, GLFW_KEY_LEFT_SHIFT)) {
        camera_distance += 0.03f;
      } else {
        camera_angle_vertical -= 0.03f;
      }
    }
    // Return to initial view
    if(glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        camera_angle_horizontal = 0.45f;
        camera_angle_vertical = 0.6f;
        camera_distance = 0.5f;
    }

    // Prevents the object from inverting rotation direction
    camera_angle_vertical = glm::clamp(
      camera_angle_vertical,
      glm::radians(-85.0f),
      glm::radians(85.0f)
    );
    // Prevents the object from inverting zoom direction
    camera_distance = glm::clamp(
      camera_distance, 0.2f, 4.0f
    );

    float camX = cos(camera_angle_vertical)*sin(camera_angle_horizontal)*camera_distance;
    float camY = sin(camera_angle_vertical)*camera_distance;
    float camZ = cos(camera_angle_vertical)*cos(camera_angle_horizontal)*camera_distance;
    view = glm::lookAt(
      glm::vec3(camX, camY, camZ),
      glm::vec3(0.0f, 0.0f, 0.0f),
      glm::vec3(0.0f, 1.0f, 0.0f)
    );
    
    // Projection
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    
    // Avoid exception from null division
    if(height == 0) {
      glfwPollEvents();
      continue;
    }
    glm::mat4 projection = glm::mat4(1.0f);
    projection = glm::perspective(
      glm::radians(45.0f),
      (float)width / (float)height,
      0.1f,
      100.0f
    );

    
    // pass transformation matrices to the shader
    // note: currently we set the projection matrix each frame, but since the
    // projection matrix rarely changes it's often best practice to set it
    // outside the main loop only once.
    geometry_shader.setUniformMat4("model", model);
    geometry_shader.setUniformMat4("view", view);
    geometry_shader.setUniformMat4("projection", projection);

    // Switch beetween lined wireframe and full
    if(key_pressed(window, GLFW_KEY_W)) {
      full_wireframe = !full_wireframe;
    }
    if(full_wireframe) {
      glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // View the textures
    } else {
      glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); // View the wireframe
    }

    //-------------------------------------------------------------------------

    /*
            D-R-A-W-I-N-G
    */

    glBindVertexArray(VertexArrayID);

    // Draw the triangles
    for(const auto& material : material_indices) {
      glBindTexture(GL_TEXTURE_2D, textures.at(material.first));
      glUniform1i(TextureID, 0);

      glDrawElements(
        GL_TRIANGLES,
        material.second.size(),
        GL_UNSIGNED_SHORT,
        (void*)(material_offsets[material.first] * sizeof(unsigned short))
      );
    }

    //-------------------------------------------------------------------------

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  // Cleaning
  glDeleteBuffers(1, &vertexbuffer);
  glDeleteBuffers(1, &normalbuffer);
  glDeleteBuffers(1, &elementbuffer);
  glDeleteBuffers(1, &radiosity_vbo);
  glDeleteVertexArrays(1, &VertexArrayID);
  glDeleteVertexArrays(1, &radiosity_vao);
  glDeleteProgram(geometry_shader.ID);
  glfwTerminate();

  return 0;
}

void escapeInput(GLFWwindow *window) {
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

bool key_pressed(GLFWwindow* window, int key) {
  static std::unordered_map<int,bool> key_states;
  if(glfwGetKey(window, key) == GLFW_PRESS) {
    if(!key_states[key]) {
      key_states[key] = true;
      return true;
    }
  } else {
    key_states[key] = false;
  }
  return false;
}
