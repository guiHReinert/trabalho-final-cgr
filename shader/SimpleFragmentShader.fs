#version 450 core

in vec2 UV;
out vec3 color;

uniform sampler2D texture_diffuse0;

void main() {
    color = texture(texture_diffuse0, UV).rgb;
}