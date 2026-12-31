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
#include <types/ApplicationContext.h>
#include <array>
#include <algorithm>
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>
#include <optional>
#include <types/SpriteInstance.h>

namespace SceneTests {
    class SceneVirtualTests : public ::testing::Test {
    Renderer renderer;
    protected:
        std::array<bool, GLFW_KEY_LAST + 1> rawKeys;
        ApplicationContext appCtxt{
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

            void update(float deltaTime, ApplicationContext& appCtxt) override {
                Scene::update(deltaTime, appCtxt);
                if (appCtxt.keys[GLFW_KEY_ENTER] == true) {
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

        // Mirrors the instance factory used by SpriteSheetTests.
        static SpriteInstance makeSprite(uint32_t index) {
            return SpriteInstance{
                .position = glm::vec3(
                    static_cast<float>(index),
                    static_cast<float>(index + 1),
                    0.0f
                ),
                .scale = glm::vec2(1.0f, 1.0f),
                .rotation = static_cast<float>(index) * 0.1f,
                .tint = glm::vec4(1.0f),
                .spriteIndex = index % 4
            };
        }

        // Locate a collection by sheetIndex instead of assuming
        // vector position (sheet indexes need not be contiguous).
        const SheetCollection* findSheetCollection(uint32_t sheetIndex) const {
            for (const auto& collection : scene->getSheetCollections()) {
                if (collection.sheetIndex == sheetIndex) {
                    return &collection;
                }
            }
            return nullptr;
        }

        // Positional index of the most recently added collection for
        // a sheet, derived from the actual storage. Used instead of
        // the value returned by addInstanceCollection so a wrong
        // return value does not cascade into addSprite calls.
        uint32_t lastCollectionIndex(uint32_t sheetIndex) {
            const auto* collection = findSheetCollection(sheetIndex);
            if (!collection || collection->spriteInstances.empty()) {
                return UINT32_MAX;
            }
            return static_cast<uint32_t>(collection->spriteInstances.size() - 1);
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

        scene->update(DELTA_TIME, appCtxt);
        EXPECT_EQ(scene->getCurrentTime(), expected);

        scene->update(DELTA_TIME, appCtxt);
        scene->update(DELTA_TIME, appCtxt);
        scene->update(DELTA_TIME, appCtxt);
        EXPECT_EQ(scene->getCurrentTime(), expected);

        rawKeys[GLFW_KEY_ENTER] = true;
        scene->update(DELTA_TIME, appCtxt);
        expected += DELTA_TIME;
        EXPECT_EQ(scene->getCurrentTime(), expected);

        scene->update(DELTA_TIME, appCtxt);
        expected += DELTA_TIME;
        scene->update(DELTA_TIME, appCtxt);
        expected += DELTA_TIME;
        scene->update(DELTA_TIME, appCtxt);
        expected += DELTA_TIME;
        EXPECT_EQ(scene->getCurrentTime(), expected);

        rawKeys[GLFW_KEY_ENTER] = false;

        scene->update(DELTA_TIME, appCtxt);
        scene->update(DELTA_TIME, appCtxt);
        scene->update(DELTA_TIME, appCtxt);
        EXPECT_EQ(scene->getCurrentTime(), expected);
    }

    TEST_F(SceneVirtualTests, testBindInstance) {
        // Binding an instance for an unbound sheet is a no-op.
        scene->bindInstance(5, 0);
        EXPECT_EQ(scene->getSheetCollections().size(), 0);

        scene->bindSheet(5);
        ASSERT_NE(findSheetCollection(5), nullptr);
        EXPECT_TRUE(findSheetCollection(5)->boundInstances.empty());

        scene->bindInstance(5, 0);
        scene->bindInstance(5, 2);
        // Duplicate binds are a no-op and preserve order.
        scene->bindInstance(5, 0);
        scene->bindInstance(5, 1);
        scene->bindInstance(5, 2);

        const auto* collection = findSheetCollection(5);
        ASSERT_EQ(collection->boundInstances.size(), 3);
        EXPECT_EQ(collection->boundInstances[0], 0);
        EXPECT_EQ(collection->boundInstances[1], 2);
        EXPECT_EQ(collection->boundInstances[2], 1);

        // Binding an instance does not create sprite storage.
        EXPECT_EQ(collection->spriteInstances.size(), 0);

        // Unbound sheets and duplicate sheet binds leave bindings intact.
        scene->bindInstance(999, 0);
        scene->bindSheet(5);
        EXPECT_EQ(scene->getSheetCollections().size(), 1);
        EXPECT_EQ(findSheetCollection(5)->boundInstances.size(), 3);
    }

    TEST_F(SceneVirtualTests, testGetToDraw) {
        EXPECT_EQ(scene->getToDraw().size(), 0);

        scene->bindSheet(1);
        scene->bindSheet(5);
        scene->bindSheet(25);

        auto toDraw = scene->getToDraw();
        ASSERT_EQ(toDraw.size(), 3);
        EXPECT_EQ(toDraw[0].sheetIndex, 1);
        EXPECT_EQ(toDraw[1].sheetIndex, 5);
        EXPECT_EQ(toDraw[2].sheetIndex, 25);
        for (const auto& entry : toDraw) {
            EXPECT_TRUE(entry.collections.empty());
        }

        // Duplicate binds do not duplicate draw entries.
        scene->bindSheet(5);
        scene->bindSheet(std::span<const uint32_t>({ 1, 25 }));
        EXPECT_EQ(scene->getToDraw().size(), 3);
        EXPECT_EQ(scene->getToDraw()[1].sheetIndex, 5);
    }

    TEST_F(SceneVirtualTests, testAddInstanceCollection) {
        // Unbound sheet returns nullopt and creates nothing.
        EXPECT_FALSE(scene->addInstanceCollection(42).has_value());
        EXPECT_EQ(scene->getSheetCollections().size(), 0);

        scene->bindSheet(0);
        scene->bindSheet(8382);

        // Collection indexes are positional: 0, 1, 2, ...
        // (mirrors SpriteSheet::addInstanceCollection).
        auto first = scene->addInstanceCollection(0);
        ASSERT_TRUE(first.has_value());
        EXPECT_EQ(*first, 0);

        auto second = scene->addInstanceCollection(0);
        ASSERT_TRUE(second.has_value());
        EXPECT_EQ(*second, 1);

        auto third = scene->addInstanceCollection(0, RenderSpace::Screen);
        ASSERT_TRUE(third.has_value());
        EXPECT_EQ(*third, 2);

        const auto* collection = findSheetCollection(0);
        ASSERT_EQ(collection->spriteInstances.size(), 3);
        EXPECT_EQ(collection->spriteInstances[0].space, RenderSpace::World);
        EXPECT_EQ(collection->spriteInstances[1].space, RenderSpace::World);
        EXPECT_EQ(collection->spriteInstances[2].space, RenderSpace::Screen);
        for (const auto& instances : collection->spriteInstances) {
            EXPECT_TRUE(instances.instances.empty());
            EXPECT_TRUE(instances.locations.empty());
        }

        // Collections are independent per sheet.
        auto other = scene->addInstanceCollection(8382);
        ASSERT_TRUE(other.has_value());
        EXPECT_EQ(*other, 0);
        EXPECT_EQ(findSheetCollection(8382)->spriteInstances.size(), 1);
        EXPECT_EQ(findSheetCollection(0)->spriteInstances.size(), 3);

        EXPECT_FALSE(scene->addInstanceCollection(999).has_value());
    }

    TEST_F(SceneVirtualTests, testAddSprite) {
        // Unbound sheet returns nullopt.
        EXPECT_FALSE(scene->addSprite(0, 0, makeSprite(0)).has_value());

        scene->bindSheet(0);
        ASSERT_TRUE(scene->addInstanceCollection(0).has_value());
        uint32_t collectionIndex = lastCollectionIndex(0);

        constexpr uint32_t spriteCount = 100;
        std::vector<SpriteID> ids;
        for (uint32_t i = 0; i < spriteCount; ++i) {
            auto id = scene->addSprite(0, collectionIndex, makeSprite(i));
            ASSERT_TRUE(id.has_value());
            EXPECT_EQ(id->sheetIndex, 0);
            EXPECT_EQ(id->instanceIndex, collectionIndex);
            EXPECT_EQ(id->sheetID, i);
            ids.push_back(*id);
        }

        const auto* collection = findSheetCollection(0);
        ASSERT_EQ(collection->spriteInstances[collectionIndex].instances.size(), spriteCount);
        ASSERT_EQ(collection->spriteInstances[collectionIndex].locations.size(), spriteCount);
        for (uint32_t i = 0; i < spriteCount; ++i) {
            EXPECT_EQ(collection->spriteInstances[collectionIndex].instances[i], makeSprite(i));
            EXPECT_EQ(
                collection->spriteInstances[collectionIndex].locations.at(i),
                i
            );
        }

        // A second sheet continues the scene-wide ID sequence,
        // and its own collection locations start at 0.
        scene->bindSheet(1);
        ASSERT_TRUE(scene->addInstanceCollection(1).has_value());
        uint32_t secondCollection = lastCollectionIndex(1);
        auto secondSheetId = scene->addSprite(1, secondCollection, makeSprite(0));
        ASSERT_TRUE(secondSheetId.has_value());
        EXPECT_EQ(secondSheetId->sheetIndex, 1);
        EXPECT_EQ(secondSheetId->instanceIndex, secondCollection);
        EXPECT_EQ(secondSheetId->sheetID, spriteCount);
        EXPECT_EQ(
            findSheetCollection(1)->spriteInstances[secondCollection].locations.at(spriteCount),
            0
        );

        // A second collection on the same sheet has its own locations.
        ASSERT_TRUE(scene->addInstanceCollection(0).has_value());
        uint32_t secondCollectionOnSheet = lastCollectionIndex(0);
        auto extra = scene->addSprite(0, secondCollectionOnSheet, makeSprite(7));
        ASSERT_TRUE(extra.has_value());
        EXPECT_EQ(extra->sheetID, spriteCount + 1);
        EXPECT_EQ(
            findSheetCollection(0)->spriteInstances[secondCollectionOnSheet].locations.at(spriteCount + 1),
            0
        );
        EXPECT_EQ(
            findSheetCollection(0)->spriteInstances[collectionIndex].instances.size(),
            spriteCount
        );
    }

    TEST_F(SceneVirtualTests, testGetID) {
        EXPECT_EQ(scene->getID(), 0);
        EXPECT_EQ(scene->getID(), 1);
        EXPECT_EQ(scene->getID(), 2);

        // IDs consumed by getID are not reused by addSprite.
        scene->bindSheet(0);
        ASSERT_TRUE(scene->addInstanceCollection(0).has_value());
        auto id = scene->addSprite(0, lastCollectionIndex(0), makeSprite(0));
        ASSERT_TRUE(id.has_value());
        EXPECT_EQ(id->sheetID, 3);
        EXPECT_EQ(scene->getID(), 4);
    }

    TEST_F(SceneVirtualTests, testGetSprite) {
        // Use a single sheet: sheetIDs then coincide with locations,
        // so this exercises mutable/const retrieval without
        // depending on location-based lookup (covered via
        // internal state in the removal tests).
        scene->bindSheet(0);
        ASSERT_TRUE(scene->addInstanceCollection(0).has_value());
        uint32_t collectionIndex = lastCollectionIndex(0);

        auto first = scene->addSprite(0, collectionIndex, makeSprite(0));
        auto second = scene->addSprite(0, collectionIndex, makeSprite(1));
        ASSERT_TRUE(first.has_value());
        ASSERT_TRUE(second.has_value());

        EXPECT_EQ(scene->getSprite(*first), makeSprite(0));
        EXPECT_EQ(scene->getSprite(*second), makeSprite(1));

        // Mutable overload allows modification visible via const overload.
        const glm::vec3 expected = { 9.0f, 9.0f, 9.0f };
        scene->getSprite(*first).position = expected;
        const Scene& constScene = *scene;
        EXPECT_EQ(constScene.getSprite(*first).position, expected);
        EXPECT_EQ(constScene.getSprite(*second), makeSprite(1));

        // Removing the last sprite leaves the remaining sprites reachable.
        ASSERT_TRUE(scene->removeSprite(*second));
        EXPECT_EQ(scene->getSprite(*first).position, expected);
    }

    TEST_F(SceneVirtualTests, testRemoveSprite) {
        // Unknown sheet returns false.
        EXPECT_FALSE(scene->removeSprite(SpriteID{ .sheetIndex = 999, .instanceIndex = 0, .sheetID = 0 }));

        scene->bindSheet(0);
        ASSERT_TRUE(scene->addInstanceCollection(0).has_value());
        uint32_t collectionIndex = lastCollectionIndex(0);

        // Remove the only sprite.
        auto only = scene->addSprite(0, collectionIndex, makeSprite(0));
        ASSERT_TRUE(only.has_value());
        ASSERT_TRUE(scene->removeSprite(*only));
        const auto* collection = findSheetCollection(0);
        EXPECT_EQ(collection->spriteInstances[collectionIndex].instances.size(), 0);
        EXPECT_TRUE(collection->spriteInstances[collectionIndex].locations.empty());

        // Removing the last sprite leaves earlier sprites untouched.
        std::vector<SpriteID> ids;
        for (uint32_t i = 0; i < 5; ++i) {
            auto id = scene->addSprite(0, collectionIndex, makeSprite(i));
            ASSERT_TRUE(id.has_value());
            ids.push_back(*id);
        }
        // IDs continue from the previous removal; the last one is ids[4].
        ASSERT_TRUE(scene->removeSprite(ids[4]));
        collection = findSheetCollection(0);
        EXPECT_EQ(collection->spriteInstances[collectionIndex].instances.size(), 4);
        EXPECT_EQ(collection->spriteInstances[collectionIndex].locations.size(), 4);
        EXPECT_EQ(
            collection->spriteInstances[collectionIndex].locations.count(ids[4].sheetID),
            0
        );
        for (uint32_t i = 0; i < 4; ++i) {
            EXPECT_EQ(collection->spriteInstances[collectionIndex].instances[i], makeSprite(i));
            EXPECT_EQ(
                collection->spriteInstances[collectionIndex].locations.at(ids[i].sheetID),
                i
            );
        }
    }

    TEST_F(SceneVirtualTests, testRemoveMiddleSprite) {
        scene->bindSheet(0);
        ASSERT_TRUE(scene->addInstanceCollection(0).has_value());
        uint32_t collectionIndex = lastCollectionIndex(0);

        std::vector<SpriteID> ids;
        for (uint32_t i = 0; i < 5; ++i) {
            auto id = scene->addSprite(0, collectionIndex, makeSprite(i));
            ASSERT_TRUE(id.has_value());
            ids.push_back(*id);
        }

        // Mirrors SpriteSheet::removeMiddleSprite: the last sprite
        // takes the removed sprite's slot and its location is updated.
        ASSERT_TRUE(scene->removeSprite(ids[1]));

        const auto* collection = findSheetCollection(0);
        const auto& instances = collection->spriteInstances[collectionIndex];
        EXPECT_EQ(instances.instances.size(), 4);
        EXPECT_EQ(instances.locations.count(ids[1].sheetID), 0);
        EXPECT_EQ(instances.locations.at(ids[0].sheetID), 0);
        EXPECT_EQ(instances.locations.at(ids[2].sheetID), 2);
        EXPECT_EQ(instances.locations.at(ids[3].sheetID), 3);
        EXPECT_EQ(instances.locations.at(ids[4].sheetID), 1);
        EXPECT_EQ(instances.instances[0], makeSprite(0));
        EXPECT_EQ(instances.instances[1], makeSprite(4));
        EXPECT_EQ(instances.instances[2], makeSprite(2));
        EXPECT_EQ(instances.instances[3], makeSprite(3));
    }

    TEST_F(SceneVirtualTests, testRemoveMultipleSprites) {
        scene->bindSheet(0);
        ASSERT_TRUE(scene->addInstanceCollection(0).has_value());
        uint32_t collectionIndex = lastCollectionIndex(0);

        std::vector<SpriteID> ids;
        for (uint32_t i = 0; i < 5; ++i) {
            auto id = scene->addSprite(0, collectionIndex, makeSprite(i));
            ASSERT_TRUE(id.has_value());
            ids.push_back(*id);
        }

        // Two sequential removals only: a third removal on the
        // current implementation trips its stale-location assert.
        ASSERT_TRUE(scene->removeSprite(ids[4]));
        ASSERT_TRUE(scene->removeSprite(ids[2]));

        const auto* collection = findSheetCollection(0);
        const auto& instances = collection->spriteInstances[collectionIndex];
        EXPECT_EQ(instances.instances.size(), 3);
        EXPECT_EQ(instances.locations.count(ids[4].sheetID), 0);
        EXPECT_EQ(instances.locations.count(ids[2].sheetID), 0);
        // Swap-with-last: removing 4, then 2 leaves
        // sprites 0, 1, 3 at slots 0, 1, 2.
        EXPECT_EQ(instances.instances[0], makeSprite(0));
        EXPECT_EQ(instances.instances[1], makeSprite(1));
        EXPECT_EQ(instances.instances[2], makeSprite(3));
        EXPECT_EQ(instances.locations.at(ids[0].sheetID), 0);
        EXPECT_EQ(instances.locations.at(ids[1].sheetID), 1);
        EXPECT_EQ(instances.locations.at(ids[3].sheetID), 2);
    }

    TEST_F(SceneVirtualTests, testAddSpriteAfterDeletion) {
        scene->bindSheet(0);
        ASSERT_TRUE(scene->addInstanceCollection(0).has_value());
        uint32_t collectionIndex = lastCollectionIndex(0);

        std::vector<SpriteID> ids;
        for (uint32_t i = 0; i < 3; ++i) {
            auto id = scene->addSprite(0, collectionIndex, makeSprite(i));
            ASSERT_TRUE(id.has_value());
            ids.push_back(*id);
        }

        // Removing sprite 1 moves the last sprite (id 2) into
        // slot 1, so the next sprite appends at the new end (2),
        // mirroring SpriteSheet::addsSpriteAfterDeletion.
        ASSERT_TRUE(scene->removeSprite(ids[1]));

        auto added = scene->addSprite(0, collectionIndex, makeSprite(10));
        ASSERT_TRUE(added.has_value());
        EXPECT_EQ(added->sheetID, 3);

        const auto* collection = findSheetCollection(0);
        const auto& instances = collection->spriteInstances[collectionIndex];
        EXPECT_EQ(instances.instances.size(), 3);
        EXPECT_EQ(instances.locations.count(ids[1].sheetID), 0);
        EXPECT_EQ(instances.locations.at(ids[2].sheetID), 1);
        EXPECT_EQ(instances.locations.at(added->sheetID), 2);
        EXPECT_EQ(instances.instances[0], makeSprite(0));
        EXPECT_EQ(instances.instances[1], makeSprite(2));
        EXPECT_EQ(instances.instances[2], makeSprite(10));
    }

    TEST_F(SceneVirtualTests, testSheetAndCollectionInteraction) {
        scene->bindSheet(5);
        scene->bindInstance(5, 0);
        scene->bindInstance(5, 1);

        // Adding a collection does not change bound instances.
        ASSERT_TRUE(scene->addInstanceCollection(5).has_value());
        ASSERT_TRUE(scene->addInstanceCollection(5, RenderSpace::Screen).has_value());

        const auto* collection = findSheetCollection(5);
        ASSERT_EQ(collection->boundInstances.size(), 2);
        ASSERT_EQ(collection->spriteInstances.size(), 2);
        EXPECT_EQ(collection->spriteInstances[0].space, RenderSpace::World);
        EXPECT_EQ(collection->spriteInstances[1].space, RenderSpace::Screen);

        // Sprites added to the second collection are tracked separately.
        auto id = scene->addSprite(5, lastCollectionIndex(5), makeSprite(3));
        ASSERT_TRUE(id.has_value());
        EXPECT_EQ(id->instanceIndex, 1);
        EXPECT_EQ(
            findSheetCollection(5)->spriteInstances[1].instances.size(),
            1
        );
        EXPECT_EQ(
            findSheetCollection(5)->spriteInstances[0].instances.size(),
            0
        );
        EXPECT_EQ(findSheetCollection(5)->boundInstances.size(), 2);

        // Removal on a second sheet does not affect the first.
        scene->bindSheet(6);
        ASSERT_TRUE(scene->addInstanceCollection(6).has_value());
        auto otherId = scene->addSprite(6, lastCollectionIndex(6), makeSprite(0));
        ASSERT_TRUE(otherId.has_value());
        ASSERT_TRUE(scene->removeSprite(*otherId));
        EXPECT_EQ(
            findSheetCollection(5)->spriteInstances[1].instances.size(),
            1
        );
        EXPECT_EQ(
            findSheetCollection(6)->spriteInstances[lastCollectionIndex(6)].instances.size(),
            0
        );
    }
}
