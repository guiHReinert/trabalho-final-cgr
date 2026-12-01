#ifndef STANDART_HPP
#define STANDART_HPP

#include <bits/stdc++.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstddef>

using namespace glm;
namespace fs = std::filesystem;

struct RadiosityVertex {
  glm::vec3 position;
  glm::vec3 normal;
  glm::vec2 uv;
  glm::vec3 rgbID;
};

void framebuffer_size_callback(GLFWwindow* window, int width, int height);  
void escapeInput(GLFWwindow *window);

#endif