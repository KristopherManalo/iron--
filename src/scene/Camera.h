#pragma once

#include <glm/glm.hpp>

class Camera {
public:
	glm::vec2 position{ 0.0f, 0.0f };
	float rotation = 0.0f;
	float zoom = 1.0f;
	Camera(
		float width,
		float height
	);

	glm::mat4 getViewMatrix() const;
	glm::mat4 getProjectionMatrix() const;
private:
	float width;
	float height;
};

/// @brief 3D camera: position plus yaw/pitch/roll orientation,
/// perspective projection. Drives the MeshRenderer; the 2D
/// Camera above still drives the world SpriteRenderer.
class Camera3d {
public:
	glm::vec3 position{ 0.0f, 0.0f, 5.0f };
	float yaw = 0.0f;
	float pitch = 0.0f;
	float roll = 0.0f;
	float fov = glm::radians(45.0f);
	float nearPlane = 0.1f;
	float farPlane = 100.0f;

	Camera3d(
		float width = 1280.0f,
		float height = 720.0f,
		glm::vec3 position = { 0.0f, 0.0f, 5.0f },
		float yaw = 0.0f,
		float pitch = 0.0f,
		float roll = 0.0f,
		float fov = glm::radians(45.0f),
		float nearPlane = 0.1f,
		float farPlane = 100.0f
	);

	void setSize(float width, float height);

	glm::mat4 getViewMatrix() const;
	glm::mat4 getProjectionMatrix() const;

	/// @brief World-space direction the camera looks along
	/// (-Z when yaw/pitch are zero).
	glm::vec3 getForward() const;
	/// @brief World-space right direction.
	glm::vec3 getRight() const;
	/// @brief World-space up direction.
	glm::vec3 getUp() const;
private:
	float width;
	float height;

	/// @brief Rotation mapping camera-space vectors to world
	/// space: Ry(yaw) * Rx(pitch) * Rz(roll).
	glm::mat4 orientation() const;
};
