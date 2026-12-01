#version 450 core

in vec3 fragPos;
in vec3 normal;
in vec2 textureCoord;
in vec3 ID;

layout (location = 0) out vec3 worldspacePosition;
layout (location = 1) out vec3 worldspaceNormal;
layout (location = 2) out vec3 triangleID;
layout (location = 3) out vec3 UV;

void main() {
  worldspacePosition = fragPos;
  worldspaceNormal = normal;
  triangleID = ID;
  UV = vec3(textureCoord, 0.0);
}