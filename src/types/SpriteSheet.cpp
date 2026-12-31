#include "SpriteSheet.h"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <resources/Buffer.h>
#include <resources/Texture.h>
#include "SpriteInstance.h"
#include "SpriteUV.h"
#include <Vulkan/VkContext.h>
#include <vulkan/vulkan_core.h>

SpriteSheet::SpriteSheet(
	VkContext& ctxt,
	const std::string& texturePath,
	const std::vector<SpriteUV>& sprites,
	uint32_t maxAmount
) {
	if (sprites.empty()) {
		throw std::invalid_argument(
			"SpriteSheet requirest at least one sprite"
		);
	}
	texture = std::make_unique<Texture>(
		ctxt,
		texturePath
	);

	createAtlasBuffer(
		ctxt,
		sprites
	);

	spriteCount = sprites.size();
	maxInstances = maxAmount;
}

SpriteSheet::~SpriteSheet() {
	this->cleanup();
}

void SpriteSheet::cleanup() {
	texture.reset();
	atlasBuffer.reset();
}

Texture& SpriteSheet::getTexture() {
	return *texture;
}

Buffer& SpriteSheet::getAtlasBuffer() {
	return *atlasBuffer;
}

VkDeviceSize SpriteSheet::getAtlasBufferSize() const {
	return atlusBufferSize;
}

uint32_t SpriteSheet::getSpriteCount() const {
	return spriteCount;
}

uint32_t SpriteSheet::getInstanceCount(
	uint32_t instanceIndex
) const {
	return instancesCollection[instanceIndex].instances.size();
}

uint32_t SpriteSheet::getMaxInstances() const {
	return maxInstances;
}

RenderSpace SpriteSheet::getRenderSpace(uint32_t instanceIndex) const
{
	return instancesCollection[instanceIndex].space;
}

uint32_t SpriteSheet::addInstanceCollection(
	RenderSpace space
) {
	instancesCollection.push_back(
		SpriteInstances{
			.instances = {},
			.locations = {},
			.locationToId = {},
			.space = space
		}
	);
	return (instancesCollection.size() - 1);
}

bool SpriteSheet::removeInstanceCollection(
	uint32_t instanceIndex
) {
	return false;
}

uint32_t SpriteSheet::addSprite(
	uint32_t instanceIndex,
	const SpriteInstance& instance
) {
	if (instancesCollection[instanceIndex].instances.size() 
        >= maxInstances
    ) {
		throw std::length_error(
			"SpriteSheet instance capacity exceeded"
		);
	}
	if (instance.spriteIndex >= spriteCount) {
		throw std::out_of_range(
			"Invalid sprite atlas index"
		);
	}

	uint32_t id = getID();
	uint32_t location = static_cast<uint32_t>(
		instancesCollection[instanceIndex].instances.size()
		);
	instancesCollection[instanceIndex].instances.push_back(instance);
	instancesCollection[instanceIndex].locations.emplace(id, location);
	instancesCollection[instanceIndex].locationToId.emplace(location, id);

	return id;
}

bool SpriteSheet::removeSprite(
	uint32_t instanceIndex,
	uint32_t id
) {
	std::optional<uint32_t> location 
		= getSpriteLocation(instanceIndex, id);

	// If id not found
	if (!location.has_value()) {
		return false;
	}

	auto& collection = instancesCollection[instanceIndex];
	uint32_t lastIndex = static_cast<uint32_t>(
		collection.instances.size() - 1
    );

	if (*location != lastIndex) {
		// O(1) lookup via the reverse map, instead of scanning
		// every location entry for the one occupying lastIndex.
		auto movedIt = collection.locationToId.find(lastIndex);
		assert(movedIt != collection.locationToId.end());
		uint32_t movedId = movedIt->second;

		// The last sprite takes the deleted sprite's position.
		collection.instances[*location]
			= std::move(collection.instances[lastIndex]);

		// Update the moved sprite's location in both maps.
		collection.locations[movedId] = *location;
		collection.locationToId[*location] = movedId;
		collection.locationToId.erase(lastIndex);
	} else {
		collection.locationToId.erase(*location);
	}

	collection.instances.pop_back();
	collection.locations.erase(id);

	return true;
}

SpriteInstance& SpriteSheet::getSprite(
	uint32_t instanceIndex,
	uint32_t id
) {
	std::optional<uint32_t> location 
		= getSpriteLocation(instanceIndex, id);

	if (location.has_value()) {
		return instancesCollection[instanceIndex]
			.instances[location.value()];
	}
	else {
		throw std::out_of_range("Could not locate sprite ID");
	}
}
const SpriteInstance& SpriteSheet::getSprite(
	uint32_t instanceIndex,
	uint32_t id
) const {
	std::optional<uint32_t> location 
		= getSpriteLocation(instanceIndex, id);

	if (location.has_value()) {
		return instancesCollection[instanceIndex]
			.instances[location.value()];
	}
	else {
		throw std::out_of_range("Could not locate sprite ID");
	}
}


SpriteInstances* SpriteSheet::getSprites(
	uint32_t instanceIndex
) { 
	return &this->instancesCollection[instanceIndex];
}

std::optional<uint32_t> SpriteSheet::getSpriteLocation(
	uint32_t instanceIndex,
	uint32_t id
) const {
	auto it = instancesCollection[instanceIndex].locations.find(id);
	if (it == instancesCollection[instanceIndex].locations.end()) {
		return std::nullopt;
	}
	return it->second;
}

const uint32_t SpriteSheet::getInstanceCollectionSize() const {
	return instancesCollection.size();
}

uint32_t SpriteSheet::getID() {
	uint32_t id = nextSpriteID;

	nextSpriteID++;

	return id;
}

void SpriteSheet::createAtlasBuffer(
	VkContext& ctxt,
	const std::vector<SpriteUV>& atlasSprites
) {
	atlusBufferSize =
		atlasSprites.size() * sizeof(SpriteUV);

	atlasBuffer = std::make_unique<Buffer>(
		ctxt,
		atlusBufferSize,
		VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
			| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
	);

	atlasBuffer->write(
		atlasSprites.data(),
		atlusBufferSize,
		0
	);
}
