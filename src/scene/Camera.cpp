#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

Camera::Camera(float width, float height)
	: width(width), height(height) {
}

glm::mat4 Camera::getViewMatrix() const {
	return glm::translate(
		glm::mat4(1.0f),
		-glm::vec3(position, 0.0f)
	);
}

glm::mat4 Camera::getProjectionMatrix() const {
	//return glm::ortho(
	//	0.0f,
	//	width,
	//	0.0f,
	//	height,
	//	-1.0f,
	//	1.0f
	//);
	glm::mat4 projection = glm::orthoRH_ZO(
		0.0f, width,
		0.0f, height,
		-1.0f, 1.0f
	);
	//glm::mat4 projection = glm::orthoRH_ZO(
	//	-width / 2.0f, width / 2.0f,
	//	-height / 2.0f, height / 2.0f,
	//	-1.0f, 1.0f
	//);

	//projection[1][1] *= -1.0f;

	return projection;
}

Camera3d::Camera3d(
	float width,
	float height,
	glm::vec3 position,
	float yaw,
	float pitch,
	float roll,
	float fov,
	float nearPlane,
	float farPlane
)
	: position(position),
	  yaw(yaw),
	  pitch(pitch),
	  roll(roll),
	  fov(fov),
	  nearPlane(nearPlane),
	  farPlane(farPlane),
	  width(width),
	  height(height) {
}

void Camera3d::setSize(float width, float height) {
	this->width = width;
	this->height = height;
}

glm::mat4 Camera3d::orientation() const {
	// Y-X-Z: roll is applied first, then pitch, then yaw.
	return glm::rotate(
			glm::mat4(1.0f),
			yaw,
			glm::vec3(0.0f, 1.0f, 0.0f)
		) * glm::rotate(
			glm::mat4(1.0f),
			pitch,
			glm::vec3(1.0f, 0.0f, 0.0f)
		) * glm::rotate(
			glm::mat4(1.0f),
			roll,
			glm::vec3(0.0f, 0.0f, 1.0f)
		);
}

glm::mat4 Camera3d::getViewMatrix() const {
	// View = inverse (transpose, for a pure rotation) of the
	// orientation times translation by -position: a world point
	// is first translated by -position, then rotated into
	// camera space.
	return glm::transpose(orientation()) * glm::translate(
			glm::mat4(1.0f),
			-position
		);
}

glm::mat4 Camera3d::getProjectionMatrix() const {
	float aspect = (height == 0.0f) ? 1.0f : width / height;
	return glm::perspectiveRH_ZO(
		fov,
		aspect,
		nearPlane,
		farPlane
	);
}

glm::vec3 Camera3d::getForward() const {
	return glm::vec3(orientation() * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f));
}

glm::vec3 Camera3d::getRight() const {
	return glm::vec3(orientation() * glm::vec4(1.0f, 0.0f, 0.0f, 0.0f));
}

glm::vec3 Camera3d::getUp() const {
	return glm::vec3(orientation() * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f));
}
