// Camera3dTests.cpp
#include <gtest/gtest.h>

#include "scene/Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace SceneTests {

	TEST(Camera3dTest, defaults) {
		Camera3d camera;

		EXPECT_EQ(camera.position, glm::vec3(0.0f, 0.0f, 5.0f));
		EXPECT_FLOAT_EQ(camera.yaw, 0.0f);
		EXPECT_FLOAT_EQ(camera.pitch, 0.0f);
		EXPECT_FLOAT_EQ(camera.roll, 0.0f);
		EXPECT_FLOAT_EQ(camera.fov, glm::radians(45.0f));
		EXPECT_FLOAT_EQ(camera.nearPlane, 0.1f);
		EXPECT_FLOAT_EQ(camera.farPlane, 100.0f);
	}

	TEST(Camera3dTest, defaultDirections) {
		Camera3d camera;

		EXPECT_EQ(camera.getForward(), glm::vec3(0.0f, 0.0f, -1.0f));
		EXPECT_EQ(camera.getRight(), glm::vec3(1.0f, 0.0f, 0.0f));
		EXPECT_EQ(camera.getUp(), glm::vec3(0.0f, 1.0f, 0.0f));
	}

	TEST(Camera3dTest, viewMatrixIsIdentityAtOrigin) {
		Camera3d camera(1280.0f, 720.0f, glm::vec3(0.0f, 0.0f, 0.0f));

		EXPECT_EQ(camera.getViewMatrix(), glm::mat4(1.0f));
	}

	TEST(Camera3dTest, viewMatrixTranslatesByNegativePosition) {
		Camera3d camera(1280.0f, 720.0f, glm::vec3(1.0f, 2.0f, 3.0f));

		glm::mat4 view = camera.getViewMatrix();

		glm::vec4 origin = view * glm::vec4(1.0f, 2.0f, 3.0f, 1.0f);
		EXPECT_FLOAT_EQ(origin.x, 0.0f);
		EXPECT_FLOAT_EQ(origin.y, 0.0f);
		EXPECT_FLOAT_EQ(origin.z, 0.0f);
		EXPECT_FLOAT_EQ(origin.w, 1.0f);

		EXPECT_FLOAT_EQ(view[3].x, -1.0f);
		EXPECT_FLOAT_EQ(view[3].y, -2.0f);
		EXPECT_FLOAT_EQ(view[3].z, -3.0f);
		EXPECT_FLOAT_EQ(view[3].w, 1.0f);
	}

	TEST(Camera3dTest, pointInFrontMapsToNegativeZ) {
		Camera3d camera(1280.0f, 720.0f, glm::vec3(0.0f, 0.0f, 5.0f));

		glm::vec4 mapped =
			camera.getViewMatrix() * glm::vec4(0.0f, 0.0f, 4.0f, 1.0f);
		EXPECT_FLOAT_EQ(mapped.x, 0.0f);
		EXPECT_FLOAT_EQ(mapped.y, 0.0f);
		EXPECT_FLOAT_EQ(mapped.z, -1.0f);
		EXPECT_FLOAT_EQ(mapped.w, 1.0f);
	}

	TEST(Camera3dTest, pointInFrontMapsToNegativeZWhenYawed) {
		Camera3d camera(1280.0f, 720.0f, glm::vec3(0.0f, 0.0f, 5.0f));
		camera.yaw = glm::radians(90.0f);

		// Forward is now (-1, 0, 0): two units in front is (-2, 0, 5).
		glm::vec4 mapped =
			camera.getViewMatrix() * glm::vec4(-2.0f, 0.0f, 5.0f, 1.0f);
		// cos(90 deg) is ~6e-8, not exactly 0, so use a tolerance.
		EXPECT_NEAR(mapped.x, 0.0f, 1e-6f);
		EXPECT_FLOAT_EQ(mapped.y, 0.0f);
		EXPECT_FLOAT_EQ(mapped.z, -2.0f);
		EXPECT_FLOAT_EQ(mapped.w, 1.0f);
	}

	// Trig results are only approximately axis-aligned
	// (cos(90 deg) is ~6e-8, not exactly 0), so compare
	// component-wise with float tolerance instead of exact equality.
	TEST(Camera3dTest, yaw90TurnsForwardToNegativeX) {
		Camera3d camera;
		camera.yaw = glm::radians(90.0f);

		EXPECT_NEAR(camera.getForward().x, -1.0f, 1e-6f);
		EXPECT_NEAR(camera.getForward().y, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getForward().z, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getRight().x, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getRight().y, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getRight().z, -1.0f, 1e-6f);
		EXPECT_NEAR(camera.getUp().x, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getUp().y, 1.0f, 1e-6f);
		EXPECT_NEAR(camera.getUp().z, 0.0f, 1e-6f);
	}

	TEST(Camera3dTest, pitch90TurnsForwardToUp) {
		Camera3d camera;
		camera.pitch = glm::radians(90.0f);

		EXPECT_NEAR(camera.getForward().x, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getForward().y, 1.0f, 1e-6f);
		EXPECT_NEAR(camera.getForward().z, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getUp().x, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getUp().y, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getUp().z, 1.0f, 1e-6f);
		EXPECT_NEAR(camera.getRight().x, 1.0f, 1e-6f);
		EXPECT_NEAR(camera.getRight().y, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getRight().z, 0.0f, 1e-6f);
	}

	TEST(Camera3dTest, roll90TurnsRightToUp) {
		Camera3d camera;
		camera.roll = glm::radians(90.0f);

		EXPECT_NEAR(camera.getForward().x, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getForward().y, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getForward().z, -1.0f, 1e-6f);
		EXPECT_NEAR(camera.getRight().x, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getRight().y, 1.0f, 1e-6f);
		EXPECT_NEAR(camera.getRight().z, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getUp().x, -1.0f, 1e-6f);
		EXPECT_NEAR(camera.getUp().y, 0.0f, 1e-6f);
		EXPECT_NEAR(camera.getUp().z, 0.0f, 1e-6f);
	}

	TEST(Camera3dTest, projectionIsPerspectiveRH_ZO) {
		Camera3d camera(1280.0f, 720.0f);

		EXPECT_EQ(
			camera.getProjectionMatrix(),
			glm::perspectiveRH_ZO(
				glm::radians(45.0f),
				1280.0f / 720.0f,
				0.1f,
				100.0f
			)
		);
	}

	TEST(Camera3dTest, setSizeChangesAspect) {
		Camera3d camera(1280.0f, 720.0f);
		camera.setSize(1024.0f, 1024.0f);

		EXPECT_EQ(
			camera.getProjectionMatrix(),
			glm::perspectiveRH_ZO(
				glm::radians(45.0f),
				1.0f,
				0.1f,
				100.0f
			)
		);
		EXPECT_FLOAT_EQ(
			camera.getProjectionMatrix()[0][0],
			1.0f / glm::tan(glm::radians(45.0f) / 2.0f)
		);
	}

	TEST(Camera3dTest, customFovAndPlanesAreUsed) {
		Camera3d camera(
			800.0f, 600.0f,
			glm::vec3(0.0f, 0.0f, 0.0f),
			0.0f, 0.0f, 0.0f,
			glm::radians(60.0f),
			1.0f, 50.0f
		);

		EXPECT_EQ(
			camera.getProjectionMatrix(),
			glm::perspectiveRH_ZO(
				glm::radians(60.0f),
				800.0f / 600.0f,
				1.0f,
				50.0f
			)
		);
	}
}
