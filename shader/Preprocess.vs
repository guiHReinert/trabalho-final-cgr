#version 450 core

layout(location = 0) in vec3 vertexPosition_modelspace;
layout(location = 1) in vec3 vertexNormal_modelspace;
layout(location = 2) in vec2 vertexUV;
layout(location = 3) in vec3 vertexTriangleID;

uniform mat4 model;

out vec3 worldspacePosition;
out vec3 worldspaceNormal;
out vec3 triangleID;
out vec2 uvCoordinates;

void main() {
    vec4 worldPosition = model * vec4(vertexPosition_modelspace, 1.0);

    // Map UV coordinates to clip space.
    gl_Position = vec4(
        vertexUV.x * 2.0 - 1.0,
        vertexUV.y * 2.0 - 1.0,
        0.0,
        1.0
    );

    worldspacePosition = worldPosition.xyz;
    worldspaceNormal = normalize(
        transpose(inverse(mat3(model))) * vertexNormal_modelspace
    );

    triangleID = vertexTriangleID;
    uvCoordinates = vertexUV;
}