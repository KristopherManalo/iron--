#include "SpriteSheet.h"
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
	//RenderSpace space,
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

	//this->space = space;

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
	//return sprites.size();
	return instancesCollection[instanceIndex].instances.size();
}

uint32_t SpriteSheet::getMaxInstances() const {
	return maxInstances;
}

RenderSpace SpriteSheet::getRenderSpace(uint32_t instanceIndex) const
{
	return instancesCollection[instanceIndex].space;
}

//RenderSpace SpriteSheet::getRenderSpace() const {
//	return this->space;
//}

uint32_t SpriteSheet::addInstanceCollection(
	RenderSpace space
) {
	instancesCollection.push_back(
		SpriteInstances{
			.instances = {},
			.locations = {},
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
	//locations.emplace(id, location);
	instancesCollection[instanceIndex].locations.emplace(id, location);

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

	//uint32_t lastIndex = static_cast<uint32_t>(sprites.size() - 1);
	uint32_t lastIndex = static_cast<uint32_t>(
		instancesCollection[instanceIndex].instances.size() - 1
    );

	if (*location != lastIndex) {
		auto movedSprite = std::find_if(
			//locations.begin(),
			instancesCollection[instanceIndex].locations.begin(),
			//locations.end(),
			instancesCollection[instanceIndex].locations.end(),
			[lastIndex](const auto& entry) {
				return entry.second == lastIndex;
			}
		);

		//assert(movedSprite != locations.end());
		assert(
			movedSprite 
				!= instancesCollection[instanceIndex].locations.end()
		);
		// The last sprite takes the deleted sprite's position.
		//sprites[*location] = std::move(sprites[lastIndex]);
		instancesCollection[instanceIndex].instances[*location]
			= std::move(instancesCollection[instanceIndex].instances[lastIndex]);

		// Update the moved sprite's location.
		movedSprite->second = *location;
	}

	//sprites.pop_back();
	//locations.erase(id);
	instancesCollection[instanceIndex].instances.pop_back();
	instancesCollection[instanceIndex].locations.erase(id);

	return true;
}

SpriteInstance& SpriteSheet::getSprite(
	uint32_t instanceIndex,
	uint32_t id
) {
	std::optional<uint32_t> location 
		= getSpriteLocation(instanceIndex, id);

	if (location.has_value()) {
		//return sprites[location.value()];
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
		//return sprites[location.value()];
		return instancesCollection[instanceIndex]
			.instances[location.value()];
	}
	else {
		throw std::out_of_range("Could not locate sprite ID");
	}
}

//std::vector<SpriteInstance>* SpriteSheet::getSprites() {
//	return &this->sprites;
//}

SpriteInstances* SpriteSheet::getSprites(
	uint32_t instanceIndex
) { 
	return &this->instancesCollection[instanceIndex];
}

std::optional<uint32_t> SpriteSheet::getSpriteLocation(
	uint32_t instanceIndex,
	uint32_t id
) const {
	//auto it = locations.find(id);
	//if (it == locations.end()) {
	//	return std::nullopt;
	//}
	//return it->second;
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
