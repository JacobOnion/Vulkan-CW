#pragma once

#include <cstdint>
#include "baked_model.hpp"

#include "../labut2/vkbuffer.hpp"
#include "../labut2/allocator.hpp"
#include "../labut2/vulkan_context.hpp"


struct ColorizedMesh
{
	labut2::Buffer positions;
	labut2::Buffer colors;

	std::uint32_t vertexCount;
};

struct TexturedMesh
{
	labut2::Buffer positions;
	labut2::Buffer colors;

	std::uint32_t vertexCount;
};

struct TempleMesh
{
	std::uint32_t materialId;

	labut2::Buffer indices;
	labut2::Buffer positions;
	labut2::Buffer normals;
	labut2::Buffer texCoords;

	std::uint32_t vertexCount;
};



ColorizedMesh create_triangle_mesh( labut2::VulkanContext const&, labut2::Allocator const& );

TexturedMesh create_plane_mesh( labut2::VulkanContext const&, labut2::Allocator const& );

TexturedMesh create_sprite_mesh( labut2::VulkanContext const&, labut2::Allocator const&);

TempleMesh create_temple_mesh( labut2::VulkanContext const& aContext, labut2::Allocator const& aAllocator, BakedMeshData const& aMeshData);