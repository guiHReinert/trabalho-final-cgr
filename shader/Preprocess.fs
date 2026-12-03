#version 450 core

in vec3 worldspacePosition;
in vec3 worldspaceNormal;
in vec3 triangleID;
in vec2 uvCoordinates;

layout(location = 0) out vec3 worldspacePositionOut;
layout(location = 1) out vec3 worldspaceNormalOut;
layout(location = 2) out vec3 triangleIDOut;
layout(location = 3) out vec3 uvCoordinatesOut;

void main() {
    worldspacePositionOut = worldspacePosition;
    worldspaceNormalOut = normalize(worldspaceNormal);
    triangleIDOut = triangleID;
    uvCoordinatesOut = vec3(uvCoordinates, 0.0);
}