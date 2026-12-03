#version 450 core

layout(location = 0) in vec3 vertexPosition_modelspace;
layout(location = 2) in vec2 vertexUV;

out vec2 UV;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
  gl_Position =
    projection * view * model * vec4(vertexPosition_modelspace, 1.0);

  UV = vertexUV;
}