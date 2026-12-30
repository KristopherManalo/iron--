// SceneTests.cpp
#include <gtest/gtest.h>

#include "scene/Scene.h"

#include <cstdint>
#include <memory>
#include <renderer/Renderer.h>
#include <sstream>
#include <string>
#include <vector>
#include <span>
#include <types/UserInput.h>
#include <array>
#include <GLFW/glfw3.h>

namespace SceneTests {
    class SceneVirtualTests : public ::testing::Test {
    Renderer renderer;
    protected:
        std::array<bool, GLFW_KEY_LAST + 1> rawKeys;
        UserInput userIn{
            rawKeys,
        };

        class GenericScene : public Scene {
        public:
            GenericScene() : Scene() {
            }
            GenericScene(std::string name) : Scene(name) {
            }

            const std::string& getName() const override {
                return Scene::getName();
            }

            using Scene::initialize;
            void initialize(float inputTime) {
                currentTime = 0.0f;
                Scene::initialize();
            }

            void update(float deltaTime, UserInput& userIn) override {
                Scene::update(deltaTime, userIn);
                if (userIn.keys[GLFW_KEY_ENTER] == true) {
                    currentTime += deltaTime;
                }
            }

            const float getCurrentTime() const {
                return currentTime;
            }
        private:
            float currentTime = 0.0f;
        };

        std::unique_ptr<GenericScene> scene;
        std::ostringstream oss;

        void SetUp() override {
            scene = std::make_unique<GenericScene>();
        }

        void TearDown() override {
            scene.reset();
        }
    };

    TEST_F(SceneVirtualTests, teststdout) {
        oss << *scene;

        EXPECT_EQ(oss.str(), "Unnamed scene");

        scene.reset();

        scene = std::make_unique<GenericScene>(
            "Named scene"
        );
        
        oss << *scene;

        EXPECT_EQ(oss.str(), "Unnamed sceneNamed scene");
    }

    TEST_F(SceneVirtualTests, testBindSheet) {
        EXPECT_EQ(scene->getSheets().size(), 0);
        std::vector<uint32_t> expected;
        uint32_t expectedSize = 100;
        expected.resize(expectedSize);
        for (size_t i = 0; i < expectedSize; ++i) {
            expected[i] = i;
            scene->bindSheet(i);
        }
        EXPECT_EQ(scene->getSheetCollections().size(), expectedSize);

        // should ne no op
        for (size_t i = 0; i < expectedSize; ++i) {
            expected[i] = i;
            scene->bindSheet(i);
        }
        EXPECT_EQ(scene->getSheetCollections().size(), expectedSize);

        // check that binded collection's sheet index
        // is correct for all sheets
        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheetCollections()[i].sheetIndex, expected[i]);
        }
        EXPECT_EQ(scene->getSheetCollections().size(), expectedSize);

        // no op again
        for (size_t i = 0; i < expectedSize; ++i) {
            expected[i] = i;
            scene->bindSheet(i);
        }
        EXPECT_EQ(scene->getSheetCollections().size(), expectedSize);

        // sheet index same after no op
        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheetCollections()[i].sheetIndex, expected[i]);
        }

        // remains same after no op span bind
        scene->bindSheet(std::span<const uint32_t>({ 0, 1, 2 }));
        EXPECT_EQ(scene->getSheetCollections().size(), expectedSize);
        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheetCollections()[i].sheetIndex, expected[i]);
        }
    }

    TEST_F(SceneVirtualTests, testBindSheets) {
        EXPECT_EQ(scene->getSheets().size(), 0);
        std::span<const uint32_t> expected({ 1, 5, 25, 500, 8382, 1020099 });

        uint32_t expectedSize = expected.size();
        scene->bindSheet(expected);

        for (size_t i = 0; i < expectedSize; ++i) {
            //EXPECT_EQ(scene->getSheetsCollection()[i], expected[i]);
            EXPECT_EQ(scene->getSheetCollections()[i].sheetIndex, expected[i]);
        }
        EXPECT_EQ(scene->getSheetCollections().size(), expectedSize);
        scene->bindSheet(5);
        EXPECT_EQ(scene->getSheetCollections().size(), expectedSize);

        for (auto i : expected) {
            scene->bindSheet(i);
        }
        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheetCollections()[i].sheetIndex, expected[i]);
        }
        EXPECT_EQ(scene->getSheetCollections().size(), expectedSize);

        scene->bindSheet(expected);
        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheetCollections()[i].sheetIndex, expected[i]);
        }
        EXPECT_EQ(scene->getSheetCollections().size(), expectedSize);
    }

    TEST_F(SceneVirtualTests, testUpdate) {
        float expected = 0.0f;
        scene->initialize();
        constexpr float DELTA_TIME = 0.5f;

        scene->update(DELTA_TIME, userIn);
        EXPECT_EQ(scene->getCurrentTime(), expected);

        scene->update(DELTA_TIME, userIn);
        scene->update(DELTA_TIME, userIn);
        scene->update(DELTA_TIME, userIn);
        EXPECT_EQ(scene->getCurrentTime(), expected);

        rawKeys[GLFW_KEY_ENTER] = true;
        scene->update(DELTA_TIME, userIn);
        expected += DELTA_TIME;
        EXPECT_EQ(scene->getCurrentTime(), expected);

        scene->update(DELTA_TIME, userIn);
        expected += DELTA_TIME;
        scene->update(DELTA_TIME, userIn);
        expected += DELTA_TIME;
        scene->update(DELTA_TIME, userIn);
        expected += DELTA_TIME;
        EXPECT_EQ(scene->getCurrentTime(), expected);

        rawKeys[GLFW_KEY_ENTER] = false;

        scene->update(DELTA_TIME, userIn);
        scene->update(DELTA_TIME, userIn);
        scene->update(DELTA_TIME, userIn);
        EXPECT_EQ(scene->getCurrentTime(), expected);
    }
}
