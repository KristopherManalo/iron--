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

namespace SceneTests {
    class SceneVirtualTests : public ::testing::Test {
    Renderer renderer;
    protected:
        class GenericScene : public Scene {
        public:
            GenericScene() : Scene() {
            }
            GenericScene(std::string name) : Scene(name) {
            }

            const std::string& getName() const override {
                return Scene::getName();
            }

            void initialize() override {
                Scene::initialize();
            }

            void update(float deltaTime) override {
                Scene::update(deltaTime);
            }
        private:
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

        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheets()[i], expected[i]);
        }
    
        EXPECT_EQ(scene->getSheets().size(), expectedSize);

        scene->bindSheet(2);
        EXPECT_EQ(scene->getSheets().size(), expectedSize);

        for (size_t i = 0; i < expectedSize; ++i) {
            expected[i] = i;
            scene->bindSheet(i);
        }
        EXPECT_EQ(scene->getSheets().size(), expectedSize);

        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheets()[i], expected[i]);
        }

        scene->bindSheets(std::span<const uint32_t>({ 0, 1, 2 }));
        EXPECT_EQ(scene->getSheets().size(), expectedSize);
    }

    TEST_F(SceneVirtualTests, testBindSheets) {
        EXPECT_EQ(scene->getSheets().size(), 0);
        std::span<const uint32_t> expected({ 1, 5, 25, 500, 8382, 1020099 });

        uint32_t expectedSize = expected.size();
        scene->bindSheets(expected);

        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheets()[i], expected[i]);
        }
        EXPECT_EQ(scene->getSheets().size(), expectedSize);
        scene->bindSheet(5);
        EXPECT_EQ(scene->getSheets().size(), expectedSize);

        for (auto i : expected) {
            scene->bindSheet(i);
        }
        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheets()[i], expected[i]);
        }
        EXPECT_EQ(scene->getSheets().size(), expectedSize);

        scene->bindSheets(expected);
        for (size_t i = 0; i < expectedSize; ++i) {
            EXPECT_EQ(scene->getSheets()[i], expected[i]);
        }
        EXPECT_EQ(scene->getSheets().size(), expectedSize);
    }
}
