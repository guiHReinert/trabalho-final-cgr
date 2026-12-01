//Code adapted from https://learnopengl.com/#!Model-Loading/Mesh

#ifndef OBJECTMESH_H
#define OBJECTMESH_H

#include "global_header.hpp"

// #include <assimp/Importer.hpp>

#include "class/Shader.hpp"
#include "class/Vertex.hpp"
#include "class/Triangle.hpp"


struct Texture {
	unsigned int ID;
	std::string type;

	std::string path;
};

class ObjectMesh {
public:
	std::vector<Vertex> vertices;
	std::vector<unsigned int> indices;
	std::vector<Texture> textures;

	std::vector<Triangle> triangles;
	std::vector<Vertex> unwrappedVertices;

	std::vector<GLfloat> irradianceData;
	std::vector<GLfloat> radianceData;

	std::vector<GLfloat> worldspacePosData;
	std::vector<GLfloat> worldspaceNormalData;
	std::vector<GLfloat> idData;
	std::vector<GLfloat> uvData;

	std::vector<unsigned int> texturespaceShooterIndices;

	bool isLamp;

	float scale;
	float overallArea;
	float texelArea;

	ObjectMesh(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices, std::vector<Texture>& textures, bool isLamp, float scale);
	void draw(Shader& shaderLoader);

private:
	unsigned int VAO;
	unsigned int VBO;
	unsigned int EBO;

	void setupMesh();
};
#endif
