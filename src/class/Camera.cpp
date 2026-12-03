//Code adapted from https://learnopengl.com/code_viewer_gh.php?code=includes/learnopengl/camera.h and corresponding tutorial

#include "global_header.hpp"
#include "class/Camera.hpp"

const float Camera::YAW = -90.0f;
const float Camera::PITCH = 0.0f;
const float Camera::SPEED = 2.5f;
const float Camera::SENSITIVTY = 0.1f;
const float Camera::ZOOM = 45.0f;

Camera::Camera(
  glm::vec3 pos,
  glm::vec3 upVec,
  float yawAngle,
  float pitchAngle) : front(glm::vec3(0.0f, 0.0f, -1.0f)),
  movementSpeed(SPEED),
  mouseSensitivity(SENSITIVTY), zoom(ZOOM)
{
	position = pos;
	worldUp = upVec;
	yaw = yawAngle;
	pitch = pitchAngle;
	updateCameraVectors();
}

glm::mat4 Camera::getViewMatrix() {
    float camX = cos(angleVertical) *
                 sin(angleHorizontal) *
                 distance;

    float camY = sin(angleVertical) * distance;

    float camZ = cos(angleVertical) *
                 cos(angleHorizontal) * distance;

    glm::vec3 cameraPosition = target + glm::vec3(camX, camY, camZ);

    return glm::lookAt(
        cameraPosition,
        target,
        glm::vec3(0.0f, 1.0f, 0.0f)
    );
}

void Camera::processKeyboard(CameraMovement direction, float deltaTime) {
    float velocity = movementSpeed * deltaTime;

    glm::vec3 forward(
        sin(angleHorizontal),
        0.0f,
        cos(angleHorizontal)
    );

    glm::vec3 right(
        cos(angleHorizontal),
        0.0f,
        -sin(angleHorizontal)
    );

    if (direction == FORWARD) {
        target -= forward * velocity;
    }

    if (direction == BACKWARD) {
        target += forward * velocity;
    }

    if (direction == RIGHT) {
        target += right * velocity;
    }

    if (direction == LEFT) {
        target -= right * velocity;
    }
}

void Camera::processMouse(float xOffset, float yOffset, GLboolean constrainPitch) {
	xOffset *= mouseSensitivity;
	yOffset *= mouseSensitivity;

	yaw += xOffset;
	pitch += yOffset;

	// Make sure that when pitch is out of bounds, screen doesn't get flipped
	if (constrainPitch)
	{
		if (pitch > 89.0f)
			pitch = 89.0f;
		if (pitch < -89.0f)
			pitch = -89.0f;
	}

	// Update Front, Right and Up Vectors using the updated Euler angles
	updateCameraVectors();
}

void Camera::updateCameraVectors() {
	glm::vec3 newFront;

	newFront.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
	newFront.y = sin(glm::radians(pitch));
	newFront.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
	front = glm::normalize(newFront);

	right = glm::normalize(glm::cross(front, worldUp));
	up = glm::normalize(glm::cross(right, front));
}

void Camera::rotateHorizontal(float amount) {
  angleHorizontal += amount;
}

void Camera::rotateVertical(float amount) {
  angleVertical += amount;

  angleVertical = glm::clamp(
    angleVertical,
    glm::radians(-85.0f),
    glm::radians(85.0f)
  );
}

void Camera::zoomCamera(float amount) {
  distance += amount;
  distance = glm::clamp(distance, 0.2f, 10.0f);
}

void Camera::reset() {
    angleHorizontal = 0.45f;
    angleVertical = 0.6f;
    distance = 0.5f;
    target = glm::vec3(0.0f);
}
