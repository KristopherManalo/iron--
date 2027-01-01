#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <glm/fwd.hpp>
#include <glm/glm.hpp>
#include <vulkan/vulkan_core.h>
#include <vector>
#include <unordered_map>
#include "types/MeshVertex.h"

/// @brief Identifies a mesh instance by mesh, collection, and id.
struct MeshID {
	uint32_t meshIndex;
	uint32_t collectionIndex;
	uint32_t instanceID;
};

/// @brief One instanced draw of a mesh: a model matrix and a tint.
/// Binding 1, instanced. The mat4 is exposed as its four vec4
/// columns (locations 3-6); tint is location 7.
struct MeshInstance {
	glm::mat4 model;
	glm::vec4 tint;

	static constexpr uint32_t ATTRIBUTE_LOCATION_BASE
		= MeshVertex::ATTRIBUTE_LOCATION_BASE
		+ MeshVertex::ATTRIBUTE_COUNT;
	static constexpr uint32_t ATTRIBUTE_COUNT = 5;

	static VkVertexInputBindingDescription
		getBindingDescription() {
		VkVertexInputBindingDescription bindingDescription{};

		bindingDescription.binding = 1;
		bindingDescription.stride = sizeof(MeshInstance);
		bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;

		return bindingDescription;
	}

	static std::array<VkVertexInputAttributeDescription, 5>
		getAttributeDescriptions() {
		std::array<VkVertexInputAttributeDescription, 5>
			attributeDescriptions{};

		// glm::mat4 is column-major: column i lives at
		// offsetof(model) + i * sizeof(glm::vec4).
		for (uint32_t i = 0; i < 4; ++i) {
			attributeDescriptions[i].binding = 1;
			attributeDescriptions[i].format =
				VK_FORMAT_R32G32B32A32_SFLOAT;
			attributeDescriptions[i].offset =
				offsetof(MeshInstance, model) +
				i * sizeof(glm::vec4);
			attributeDescriptions[i].location =
				ATTRIBUTE_LOCATION_BASE + i;
		}

		attributeDescriptions[4].binding = 1;
		attributeDescriptions[4].format =
			VK_FORMAT_R32G32B32A32_SFLOAT;
		attributeDescriptions[4].offset =
			offsetof(MeshInstance, tint);
		attributeDescriptions[4].location =
			ATTRIBUTE_LOCATION_BASE + 4;

		return attributeDescriptions;
	}

	bool operator==(const MeshInstance&) const = default;
};

/// @brief A collection of mesh instances for one mesh, mirroring
/// SpriteInstances: instances plus id <-> location maps.
struct MeshInstances {
	std::vector<MeshInstance> instances;
	// <K, V>: K instance id, V location in instances.
	std::unordered_map<uint32_t, uint32_t> locations;
	// Reverse of locations: array position -> instance id.
	std::unordered_map<uint32_t, uint32_t> locationToId;
};
