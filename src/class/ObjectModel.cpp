// Adapted from:
// https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/model.h
// and the corresponding tutorial


// External
#include "WavefrontMTL.h"

// Custom
#include "global_header.hpp"
#include "class/ObjectModel.hpp"

#include "obj_loader.hpp"
#include "vboindexer.hpp"
#include "bmp_loader.hpp"

unsigned int loadTexture(
  const char* path,
  const std::string& directory
) {

  // stbi_set_flip_vertically_on_load(true);

  std::string fullFilepath =
    directory + '/' + std::string(path);

  // unsigned int textureID;
  // glGenTextures(1, &textureID);

  // int width;
  // int height;
  // int numberOfComponents;

  // unsigned char* data = stbi_load(
  //   fullFilepath.c_str(),
  //   &width,
  //   &height,
  //   &numberOfComponents,
  //   0
  // );

  GLuint textureID = loadBMP_custom(fullFilepath.c_str());

  return textureID;
}


ObjectModel::ObjectModel(
  const std::string& path,
  bool isLamp,
  float scale
) {

  this->isLamp = isLamp;
  this->scale = scale;

  loadModel(path);
}


void ObjectModel::loadModel(const std::string& path) {

  directory = path.substr(0, path.find_last_of('/'));

  // Original LearnOpenGL implementation using Assimp

  /*
  Assimp::Importer importer;

  const aiScene* scene = importer.ReadFile(
    path,
    aiProcess_Triangulate | aiProcess_CalcTangentSpace
  );

  if(
    !scene ||
    scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE ||
    !scene->mRootNode
  ) {
    std::cout
      << "ASSIMP ERROR: "
      << importer.GetErrorString()
      << std::endl;
    return;
  }

  directory = path.substr(0, path.find_last_of('/'));

  processNode(scene->mRootNode, scene);
  */

  // ------------------------------------------------------------
  // Adapted OBJ loading
  // ------------------------------------------------------------

  std::vector<glm::vec3> vertices;
  std::vector<glm::vec2> uvs;
  std::vector<glm::vec3> normals;
  std::vector<std::string> material_names;

  if(!loadOBJ(
    path.c_str(),
    vertices,
    uvs,
    normals,
    material_names
  )) {
    std::cout
      << "Failed to load OBJ: "
      << path
      << std::endl;
    return;
  }

  // ------------------------------------------------------------
  // VBO indexing
  // ------------------------------------------------------------

  std::vector<unsigned short> indices;
  std::vector<glm::vec3> indexed_vertices;
  std::vector<glm::vec2> indexed_uvs;
  std::vector<glm::vec3> indexed_normals;

  indexVBO(
    vertices,
    uvs,
    normals,
    indices,
    indexed_vertices,
    indexed_uvs,
    indexed_normals
  );

  // ------------------------------------------------------------
  // Load MTL
  // ------------------------------------------------------------

  mtl::Load mtl_loader;

  std::string mtl_path =
    directory + "/" +
    path.substr(path.find_last_of('/') + 1);

  size_t extension = mtl_path.find_last_of('.');
  mtl_path = mtl_path.substr(0, extension) + ".mtl";

  if(!mtl_loader.load(mtl_path)) {
    std::cout
      << "Failed to load MTL: "
      << mtl_path
      << std::endl;
    return;
  }

  // ------------------------------------------------------------
  // Load material textures
  // ------------------------------------------------------------

  std::vector<Texture> textures;

  for(const mtl::Material& material : mtl_loader.materials()) {

    Texture texture;

    std::string texture_path =
      directory + "/" + material.map_Kd.file.value;

    texture.ID = loadBMP_custom(texture_path.c_str());
    texture.type = "texture_diffuse";
    texture.path = material.map_Kd.file.value;

    textures.push_back(texture);
  }

  // ------------------------------------------------------------
  // Group indices by material
  // ------------------------------------------------------------

  std::unordered_map<
    std::string,
    std::vector<unsigned int>
  > material_indices;

  for(size_t i = 0; i < material_names.size(); i++) {

    material_indices[material_names[i]].push_back(indices[i * 3]);
    material_indices[material_names[i]].push_back(indices[i * 3 + 1]);
    material_indices[material_names[i]].push_back(indices[i * 3 + 2]);
  }

  // ------------------------------------------------------------
  // Create meshes
  // ------------------------------------------------------------

  for(const auto& material : material_indices) {

    std::vector<Vertex> mesh_vertices;
    std::vector<unsigned int> mesh_indices;

    std::unordered_map<unsigned int, unsigned int> vertex_map;

    for(unsigned int index : material.second) {

      auto it = vertex_map.find(index);

      if(it == vertex_map.end()) {

        Vertex vertex;

        vertex.position = indexed_vertices[index];
        vertex.normal = indexed_normals[index];
        vertex.textureCoords = indexed_uvs[index];

        vertex.tangent = glm::vec3(0.0f);
        vertex.bitangent = glm::vec3(0.0f);

        unsigned int new_index = mesh_vertices.size();

        vertex_map[index] = new_index;

        mesh_vertices.push_back(vertex);
        mesh_indices.push_back(new_index);
      }
      else {
        mesh_indices.push_back(it->second);
      }
    }

    std::vector<Texture> mesh_textures;

    for(const Texture& texture : textures) {
      if(texture.path.empty()) {
        continue;
      }

      mesh_textures.push_back(texture);
    }

    meshes.push_back(
      ObjectMesh(
        mesh_vertices,
        mesh_indices,
        mesh_textures,
        isLamp,
        scale
      )
    );
  }
}


// ------------------------------------------------------------
// Original LearnOpenGL hierarchy processing
// ------------------------------------------------------------

/*
void ObjectModel::processNode(aiNode* node, const aiScene* scene) {

  for(unsigned int i = 0; i < node->mNumMeshes; ++i) {

    aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];

    meshes.push_back(processMesh(mesh, scene));
  }

  for(unsigned int i = 0; i < node->mNumChildren; ++i) {
    processNode(node->mChildren[i], scene);
  }
}


ObjectMesh ObjectModel::processMesh(
  aiMesh* mesh,
  const aiScene* scene
) {

  // Original Assimp implementation retained for reference.

}
*/


void ObjectModel::draw(Shader& shaderLoader) {

  for(int i = 0; i < meshes.size(); ++i) {
    meshes[i].draw(shaderLoader);
  }
}


// ------------------------------------------------------------
// Original material loading through Assimp
// ------------------------------------------------------------

/*
std::vector<Texture> ObjectModel::loadMaterialTextures(
  aiMaterial* material,
  aiTextureType type,
  std::string typeName
) {

  // Original LearnOpenGL implementation retained for reference.

}
*/


// Used for adding lamp objects
void ObjectModel::addMesh(ObjectMesh mesh) {

  meshes.push_back(mesh);
}
