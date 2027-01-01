// CameraTests.cpp
#include <gtest/gtest.h>

#include "scene/Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace SceneTests {

	TEST(CameraTest, viewMatrixTranslatesByNegativePosition) {
		Camera camera(16.0f, 9.0f);
		camera.position = { 2.0f, 3.0f };

		glm::mat4 view = camera.getViewMatrix();

		// The camera position maps to the origin.
		glm::vec4 origin = view * glm::vec4(2.0f, 3.0f, 0.0f, 1.0f);
		EXPECT_FLOAT_EQ(origin.x, 0.0f);
		EXPECT_FLOAT_EQ(origin.y, 0.0f);
		EXPECT_FLOAT_EQ(origin.z, 0.0f);
		EXPECT_FLOAT_EQ(origin.w, 1.0f);

		EXPECT_FLOAT_EQ(view[3].x, -2.0f);
		EXPECT_FLOAT_EQ(view[3].y, -3.0f);
		EXPECT_FLOAT_EQ(view[3].z, 0.0f);
		EXPECT_FLOAT_EQ(view[3].w, 1.0f);
	}

	TEST(CameraTest, viewMatrixIsIdentityAtOrigin) {
		Camera camera(16.0f, 9.0f);

		EXPECT_EQ(camera.getViewMatrix(), glm::mat4(1.0f));
	}

	TEST(CameraTest, projectionIsOrthoRH_ZO) {
		Camera camera(16.0f, 9.0f);

		glm::mat4 projection = camera.getProjectionMatrix();

		EXPECT_EQ(
			projection,
			glm::orthoRH_ZO(0.0f, 16.0f, 0.0f, 9.0f, -1.0f, 1.0f)
		);
		EXPECT_FLOAT_EQ(projection[0][0], 2.0f / 16.0f);
		EXPECT_FLOAT_EQ(projection[1][1], 2.0f / 9.0f);
		// orthoRH_ZO maps zNear (-1) to 0 and zFar (1) to 1:
		// [2][2] = -1 / (zFar - zNear) and [3][2] = -zNear / (zFar - zNear).
		EXPECT_FLOAT_EQ(projection[2][2], -0.5f);
		EXPECT_FLOAT_EQ(projection[3][2], 0.5f);
	}

	TEST(CameraTest, rotationAndZoomDoNotAffectMatrices) {
		// Pins current behavior: only position and size feed the
		// matrices; rotation and zoom are stored but unused.
		Camera camera(16.0f, 9.0f);
		camera.position = { 1.0f, 2.0f };
		glm::mat4 viewBefore = camera.getViewMatrix();
		glm::mat4 projectionBefore = camera.getProjectionMatrix();

		camera.rotation = 1.3f;
		camera.zoom = 2.0f;

		EXPECT_EQ(camera.getViewMatrix(), viewBefore);
		EXPECT_EQ(camera.getProjectionMatrix(), projectionBefore);
	}
}
