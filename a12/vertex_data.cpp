#include "vertex_data.hpp"
#include "baked_model.hpp"

#include <limits>

#include <cstring> // for std::memcpy()

#include "../labut2/error.hpp"
#include "../labut2/synch.hpp"
#include "../labut2/commands.hpp"
#include "../labut2/to_string.hpp"
namespace lut = labut2;


ColorizedMesh create_triangle_mesh( labut2::VulkanContext const& aContext, labut2::Allocator const& aAllocator )
{
	// Vertex data
	static float const positions[] = {
		0.0f, -0.8f,
		-0.7f, 0.8f,
		+0.7f, 0.8f
	};
	static float const colors[] = {
		0.f, 0.f, 1.f,
		1.f, 0.f, 0.f,
		0.f, 1.f, 0.f
	};


	// Create final position and color buffers 1
	lut::Buffer vertexPosGPU = lut::create_buffer(
		aAllocator,
		sizeof(positions),
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);
	lut::Buffer vertexColGPU = lut::create_buffer(
		aAllocator,
		sizeof(colors),
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);

	lut::Buffer posStaging = lut::create_buffer(
		aAllocator,
		sizeof(positions),
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);
	lut::Buffer colStaging = lut::create_buffer(
		aAllocator,
		sizeof(colors),
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);


	void* posPtr = nullptr;
	if (auto const res = vmaMapMemory(aAllocator.allocator, posStaging.allocation, & posPtr); VK_SUCCESS != res)
	{ 
		throw lut::Error("Mapping memory for writing\n" 
		"vmaMapMemory() returned {}", lut::to_string(res) 
		);
	} 
	std::memcpy(posPtr, positions, sizeof(positions));
	vmaUnmapMemory(aAllocator.allocator, posStaging.allocation);
			
	void * colPtr = nullptr;
	if(auto const res = vmaMapMemory(aAllocator.allocator, colStaging.allocation, & colPtr); VK_SUCCESS != res)
	{
		throw lut::Error("Mapping memory for writing\n"
		"vmaMapMemory() returned {}", lut::to_string(res)
		);
	}
	std::memcpy(colPtr, colors, sizeof(colors));
	vmaUnmapMemory(aAllocator.allocator, colStaging.allocation);


	// We need to ensure that the Vulkan resources are alive until all the transfers have completed. For simplicity,
	// we will just wait for the operations to complete with a fence. A more complex solution might want to queue 
	// transfers, let these take place in the background while performing other tasks. 
	lut::Fence uploadComplete = lut::create_fence(aContext.device); 
		
	// Queue data uploads from staging buffers to the final buffers. 
	// This uses a separate command pool for simplicity. 
	lut::CommandPool uploadPool = create_command_pool(aContext); 
	VkCommandBuffer uploadCmd = alloc_command_buffer(aContext, uploadPool.handle);


	VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; 
		beginInfo.flags = 0; 
		beginInfo.pInheritanceInfo = nullptr;
			
	if (auto const res = vkBeginCommandBuffer(uploadCmd, &beginInfo); VK_SUCCESS != res)
	{
			throw lut::Error("Beginning command buffer recording\n" 
				"vkBeginCommandBuffer() returned {}", lut::to_string(res)
				);
	}
	VkBufferCopy pcopy{};
	pcopy.size = sizeof(positions);

	vkCmdCopyBuffer(uploadCmd, posStaging.buffer, vertexPosGPU.buffer, 1, &pcopy);
		
	lut::buffer_barrier(uploadCmd, vertexPosGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		);

	VkBufferCopy ccopy{};
	ccopy.size = sizeof(colors);
		
	vkCmdCopyBuffer(uploadCmd, colStaging.buffer, vertexColGPU.buffer, 1, &ccopy);
		
	lut::buffer_barrier(uploadCmd, vertexColGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		);
		
	if(auto const res = vkEndCommandBuffer(uploadCmd); VK_SUCCESS != res)
	{
		throw lut::Error("Ending command buffer recording\n"
		"vkEndCommandBuffer() returned {}", lut::to_string(res)
		);
	}

	// Submit transfer commands
	VkCommandBufferSubmitInfo submit[1]{};
	submit[0].sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
	submit[0].commandBuffer = uploadCmd;
		
	VkSubmitInfo2 submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
	submitInfo.commandBufferInfoCount = 1;
	submitInfo.pCommandBufferInfos = submit;


	if(auto const res = vkQueueSubmit2(aContext.graphicsQueue, 1, &submitInfo, 
	uploadComplete.handle); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to submit command buffer to queue\n"
		"vkQueueSubmit2() returned {}", lut::to_string(res)
		);
		}
			
	// Wait for commands to finish before we destroy the temporary resources required for the transfers (staging
	// buffers, command pool, ...)
	//
	// The code doesn’t destroy the resources implicitly – the resources are destroyed by the destructors of the
	// labut2 wrappers for the various objects once we leave the function’s scope.
	if(auto const res = vkWaitForFences(aContext.device, 1, &uploadComplete.handle, 
		VK_TRUE, std::numeric_limits<std::uint64_t>::max()); VK_SUCCESS != res)
	{
		throw lut::Error("Waiting for upload to complete\n"
		"vkWaitForFences() returned {}", lut::to_string(res)
		);
	}

	return ColorizedMesh{
		std::move(vertexPosGPU),
		std::move(vertexColGPU),
		sizeof(positions) / sizeof(float) / 2
	};
}

TexturedMesh create_plane_mesh( labut2::VulkanContext const& aContext, labut2::Allocator const& aAllocator)
{
	// Vertex data
	static float const positions[] = {
	-1.f, 0.f, -6.f, // v0
	-1.f, 0.f, +6.f, // v1
	+1.f, 0.f, +6.f, // v2

	-1.f, 0.f, -6.f, // v0
	+1.f, 0.f, +6.f, // v2
	+1.f, 0.f, -6.f // v3
	};
	
	static float const texcoord[] = {
	0.f, -6.f, // t0
	0.f, +6.f, // t1
	1.f, +6.f, // t2
	
	0.f, -6.f, // t0
	1.f, +6.f, // t2
	1.f, -6.f // t3
	};

	// Create final position and texture buffers 1
	lut::Buffer vertexPosGPU = lut::create_buffer(
		aAllocator,
		sizeof(positions),
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);
	lut::Buffer vertexColGPU = lut::create_buffer(
		aAllocator,
		sizeof(texcoord),
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);

	lut::Buffer posStaging = lut::create_buffer(
		aAllocator,
		sizeof(positions),
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);
	lut::Buffer colStaging = lut::create_buffer(
		aAllocator,
		sizeof(texcoord),
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);


	void* posPtr = nullptr;
	if (auto const res = vmaMapMemory(aAllocator.allocator, posStaging.allocation, & posPtr); VK_SUCCESS != res)
	{ 
		throw lut::Error("Mapping memory for writing\n" 
		"vmaMapMemory() returned {}", lut::to_string(res) 
		);
	} 
	std::memcpy(posPtr, positions, sizeof(positions));
	vmaUnmapMemory(aAllocator.allocator, posStaging.allocation);
			
	void * colPtr = nullptr;
	if(auto const res = vmaMapMemory(aAllocator.allocator, colStaging.allocation, & colPtr); VK_SUCCESS != res)
	{
		throw lut::Error("Mapping memory for writing\n"
		"vmaMapMemory() returned {}", lut::to_string(res)
		);
	}
	std::memcpy(colPtr, texcoord, sizeof(texcoord));
	vmaUnmapMemory(aAllocator.allocator, colStaging.allocation);


	// We need to ensure that the Vulkan resources are alive until all the transfers have completed. For simplicity,
	// we will just wait for the operations to complete with a fence. A more complex solution might want to queue 
	// transfers, let these take place in the background while performing other tasks. 
	lut::Fence uploadComplete = lut::create_fence(aContext.device); 
		
	// Queue data uploads from staging buffers to the final buffers. 
	// This uses a separate command pool for simplicity. 
	lut::CommandPool uploadPool = create_command_pool(aContext); 
	VkCommandBuffer uploadCmd = alloc_command_buffer(aContext, uploadPool.handle);


	VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; 
		beginInfo.flags = 0; 
		beginInfo.pInheritanceInfo = nullptr;
			
	if (auto const res = vkBeginCommandBuffer(uploadCmd, &beginInfo); VK_SUCCESS != res)
	{
			throw lut::Error("Beginning command buffer recording\n" 
				"vkBeginCommandBuffer() returned {}", lut::to_string(res)
				);
	}
	VkBufferCopy pcopy{};
	pcopy.size = sizeof(positions);

	vkCmdCopyBuffer(uploadCmd, posStaging.buffer, vertexPosGPU.buffer, 1, &pcopy);
		
	lut::buffer_barrier(uploadCmd, vertexPosGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		);

	VkBufferCopy ccopy{};
	ccopy.size = sizeof(texcoord);
		
	vkCmdCopyBuffer(uploadCmd, colStaging.buffer, vertexColGPU.buffer, 1, &ccopy);
		
	lut::buffer_barrier(uploadCmd, vertexColGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		);
		
	if(auto const res = vkEndCommandBuffer(uploadCmd); VK_SUCCESS != res)
	{
		throw lut::Error("Ending command buffer recording\n"
		"vkEndCommandBuffer() returned {}", lut::to_string(res)
		);
	}

	// Submit transfer commands
	VkCommandBufferSubmitInfo submit[1]{};
	submit[0].sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
	submit[0].commandBuffer = uploadCmd;
		
	VkSubmitInfo2 submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
	submitInfo.commandBufferInfoCount = 1;
	submitInfo.pCommandBufferInfos = submit;


	if(auto const res = vkQueueSubmit2(aContext.graphicsQueue, 1, &submitInfo, 
	uploadComplete.handle); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to submit command buffer to queue\n"
		"vkQueueSubmit2() returned {}", lut::to_string(res)
		);
		}
			
	// Wait for commands to finish before we destroy the temporary resources required for the transfers (staging
	// buffers, command pool, ...)
	//
	// The code doesn’t destroy the resources implicitly – the resources are destroyed by the destructors of the
	// labut2 wrappers for the various objects once we leave the function’s scope.
	if(auto const res = vkWaitForFences(aContext.device, 1, &uploadComplete.handle, 
		VK_TRUE, std::numeric_limits<std::uint64_t>::max()); VK_SUCCESS != res)
	{
		throw lut::Error("Waiting for upload to complete\n"
		"vkWaitForFences() returned {}", lut::to_string(res)
		);
	}

	return TexturedMesh{
		std::move(vertexPosGPU),
		std::move(vertexColGPU),
		sizeof(positions) / sizeof(float) / 3
	};
}

TexturedMesh create_sprite_mesh( labut2::VulkanContext const& aContext, labut2::Allocator const& aAllocator )
{
	// Vertex data
	static float const positions[] = {
		-1.5f, +1.5f, -4.f, // v0
		-1.5f, -0.5f, -4.f, // v1
		+1.5f, -0.5f, -4.f, // v2
		
		-1.5f, +1.5f, -4.f, // v0
		+1.5f, -0.5f, -4.f, // v2
		+1.5f, +1.5f, -4.f // v3
	};
		
	static float const texcoord[] = {
		0.f, 1.f, // t0
		0.f, 0.f, // t1
		1.f, 0.f, // t2

		0.f, 1.f, // t0
		1.f, 0.f, // t2
		1.f, 1.f // t3
	};

	// Create final position and texture buffers 1
	lut::Buffer vertexPosGPU = lut::create_buffer(
		aAllocator,
		sizeof(positions),
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);
	lut::Buffer vertexColGPU = lut::create_buffer(
		aAllocator,
		sizeof(texcoord),
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);

	lut::Buffer posStaging = lut::create_buffer(
		aAllocator,
		sizeof(positions),
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);
	lut::Buffer colStaging = lut::create_buffer(
		aAllocator,
		sizeof(texcoord),
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);


	void* posPtr = nullptr;
	if (auto const res = vmaMapMemory(aAllocator.allocator, posStaging.allocation, & posPtr); VK_SUCCESS != res)
	{ 
		throw lut::Error("Mapping memory for writing\n" 
		"vmaMapMemory() returned {}", lut::to_string(res) 
		);
	} 
	std::memcpy(posPtr, positions, sizeof(positions));
	vmaUnmapMemory(aAllocator.allocator, posStaging.allocation);
			
	void * colPtr = nullptr;
	if(auto const res = vmaMapMemory(aAllocator.allocator, colStaging.allocation, & colPtr); VK_SUCCESS != res)
	{
		throw lut::Error("Mapping memory for writing\n"
		"vmaMapMemory() returned {}", lut::to_string(res)
		);
	}
	std::memcpy(colPtr, texcoord, sizeof(texcoord));
	vmaUnmapMemory(aAllocator.allocator, colStaging.allocation);


	// We need to ensure that the Vulkan resources are alive until all the transfers have completed. For simplicity,
	// we will just wait for the operations to complete with a fence. A more complex solution might want to queue 
	// transfers, let these take place in the background while performing other tasks. 
	lut::Fence uploadComplete = lut::create_fence(aContext.device); 
		
	// Queue data uploads from staging buffers to the final buffers. 
	// This uses a separate command pool for simplicity. 
	lut::CommandPool uploadPool = create_command_pool(aContext); 
	VkCommandBuffer uploadCmd = alloc_command_buffer(aContext, uploadPool.handle);


	VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; 
		beginInfo.flags = 0; 
		beginInfo.pInheritanceInfo = nullptr;
			
	if (auto const res = vkBeginCommandBuffer(uploadCmd, &beginInfo); VK_SUCCESS != res)
	{
			throw lut::Error("Beginning command buffer recording\n" 
				"vkBeginCommandBuffer() returned {}", lut::to_string(res)
				);
	}
	VkBufferCopy pcopy{};
	pcopy.size = sizeof(positions);

	vkCmdCopyBuffer(uploadCmd, posStaging.buffer, vertexPosGPU.buffer, 1, &pcopy);
		
	lut::buffer_barrier(uploadCmd, vertexPosGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		);

	VkBufferCopy ccopy{};
	ccopy.size = sizeof(texcoord);
		
	vkCmdCopyBuffer(uploadCmd, colStaging.buffer, vertexColGPU.buffer, 1, &ccopy);
		
	lut::buffer_barrier(uploadCmd, vertexColGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		);
		
	if(auto const res = vkEndCommandBuffer(uploadCmd); VK_SUCCESS != res)
	{
		throw lut::Error("Ending command buffer recording\n"
		"vkEndCommandBuffer() returned {}", lut::to_string(res)
		);
	}

	// Submit transfer commands
	VkCommandBufferSubmitInfo submit[1]{};
	submit[0].sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
	submit[0].commandBuffer = uploadCmd;
		
	VkSubmitInfo2 submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
	submitInfo.commandBufferInfoCount = 1;
	submitInfo.pCommandBufferInfos = submit;


	if(auto const res = vkQueueSubmit2(aContext.graphicsQueue, 1, &submitInfo, 
	uploadComplete.handle); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to submit command buffer to queue\n"
		"vkQueueSubmit2() returned {}", lut::to_string(res)
		);
		}
			
	// Wait for commands to finish before we destroy the temporary resources required for the transfers (staging
	// buffers, command pool, ...)
	//
	// The code doesn’t destroy the resources implicitly – the resources are destroyed by the destructors of the
	// labut2 wrappers for the various objects once we leave the function’s scope.
	if(auto const res = vkWaitForFences(aContext.device, 1, &uploadComplete.handle, 
		VK_TRUE, std::numeric_limits<std::uint64_t>::max()); VK_SUCCESS != res)
	{
		throw lut::Error("Waiting for upload to complete\n"
		"vkWaitForFences() returned {}", lut::to_string(res)
		);
	}

	return TexturedMesh{
		std::move(vertexPosGPU),
		std::move(vertexColGPU),
		sizeof(positions) / sizeof(float) / 3
	};
}





TempleMesh create_temple_mesh( labut2::VulkanContext const& aContext, labut2::Allocator const& aAllocator, BakedMeshData const& aMeshData)
{
	const VkDeviceSize indexBytes = aMeshData.indices.size() * sizeof(std::uint32_t);
	const VkDeviceSize positionBytes = aMeshData.positions.size() * sizeof(glm::vec3);
	const VkDeviceSize normalBytes = aMeshData.normals.size() * sizeof(glm::vec3);
	const VkDeviceSize texcoordBytes = aMeshData.texcoords.size() * sizeof(glm::vec2);

	// Create final buffers
	lut::Buffer vertexIndexGPU = lut::create_buffer(
		aAllocator,
		indexBytes,
		VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);
	lut::Buffer vertexPosGPU = lut::create_buffer(
		aAllocator,
		positionBytes,
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);
	lut::Buffer vertexNormGPU = lut::create_buffer(
		aAllocator,
		normalBytes,
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);
	lut::Buffer vertexColGPU = lut::create_buffer(
		aAllocator,
		texcoordBytes,
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
		0, // no additional VmaAllocationCreateFlags
		VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE // or just VMA MEMORY USAGE AUTO
	);


	lut::Buffer IndexStaging = lut::create_buffer(
		aAllocator,
		indexBytes,
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);
	lut::Buffer posStaging = lut::create_buffer(
		aAllocator,
		positionBytes,
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);
	lut::Buffer normStaging = lut::create_buffer(
		aAllocator,
		normalBytes,
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);
	lut::Buffer colStaging = lut::create_buffer(
		aAllocator,
		texcoordBytes,
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
	);

	// Assign and map memory
	void* IndexPtr = nullptr;
	if (auto const res = vmaMapMemory(aAllocator.allocator, IndexStaging.allocation, & IndexPtr); VK_SUCCESS != res)
	{ 
		throw lut::Error("Mapping memory for writing\n" 
		"vmaMapMemory() returned {}", lut::to_string(res) 
		);
	} 
	std::memcpy(IndexPtr, aMeshData.indices.data(), aMeshData.indices.size() * sizeof(aMeshData.indices[0]));
	vmaUnmapMemory(aAllocator.allocator, IndexStaging.allocation);

	void* posPtr = nullptr;
	if (auto const res = vmaMapMemory(aAllocator.allocator, posStaging.allocation, & posPtr); VK_SUCCESS != res)
	{ 
		throw lut::Error("Mapping memory for writing\n" 
		"vmaMapMemory() returned {}", lut::to_string(res) 
		);
	} 
	std::memcpy(posPtr, aMeshData.positions.data(), aMeshData.positions.size() * sizeof(aMeshData.positions[0]));
	vmaUnmapMemory(aAllocator.allocator, posStaging.allocation);
		
	void * normPtr = nullptr;
	if(auto const res = vmaMapMemory(aAllocator.allocator, normStaging.allocation, & normPtr); VK_SUCCESS != res)
	{
		throw lut::Error("Mapping memory for writing\n"
		"vmaMapMemory() returned {}", lut::to_string(res)
		);
	}
	std::memcpy(normPtr, aMeshData.normals.data(), aMeshData.normals.size() * sizeof(aMeshData.normals[0]));
	vmaUnmapMemory(aAllocator.allocator, normStaging.allocation);

	void * colPtr = nullptr;
	if(auto const res = vmaMapMemory(aAllocator.allocator, colStaging.allocation, & colPtr); VK_SUCCESS != res)
	{
		throw lut::Error("Mapping memory for writing\n"
		"vmaMapMemory() returned {}", lut::to_string(res)
		);
	}
	std::memcpy(colPtr, aMeshData.texcoords.data(), aMeshData.texcoords.size() * sizeof(aMeshData.texcoords[0]));
	vmaUnmapMemory(aAllocator.allocator, colStaging.allocation);


	// We need to ensure that the Vulkan resources are alive until all the transfers have completed. For simplicity,
	// we will just wait for the operations to complete with a fence. A more complex solution might want to queue 
	// transfers, let these take place in the background while performing other tasks. 
	lut::Fence uploadComplete = lut::create_fence(aContext.device); 
		
	// Queue data uploads from staging buffers to the final buffers. 
	// This uses a separate command pool for simplicity. 
	lut::CommandPool uploadPool = create_command_pool(aContext); 
	VkCommandBuffer uploadCmd = alloc_command_buffer(aContext, uploadPool.handle);


	VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; 
		beginInfo.flags = 0; 
		beginInfo.pInheritanceInfo = nullptr;
			
	if (auto const res = vkBeginCommandBuffer(uploadCmd, &beginInfo); VK_SUCCESS != res)
	{
			throw lut::Error("Beginning command buffer recording\n" 
				"vkBeginCommandBuffer() returned {}", lut::to_string(res)
				);
	}

	VkBufferCopy icopy{};
	icopy.size = indexBytes;

	vkCmdCopyBuffer(uploadCmd, IndexStaging.buffer, vertexIndexGPU.buffer, 1, &icopy);
		
	lut::buffer_barrier(uploadCmd, vertexIndexGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_INDEX_READ_BIT
		);

	VkBufferCopy pcopy{};
	pcopy.size = positionBytes;

	vkCmdCopyBuffer(uploadCmd, posStaging.buffer, vertexPosGPU.buffer, 1, &pcopy);
		
	lut::buffer_barrier(uploadCmd, vertexPosGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		);
	
	VkBufferCopy ncopy{};
	ncopy.size = normalBytes;

	vkCmdCopyBuffer(uploadCmd, normStaging.buffer, vertexNormGPU.buffer, 1, &ncopy);
		
	lut::buffer_barrier(uploadCmd, vertexNormGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		);

	VkBufferCopy ccopy{};
	ccopy.size = texcoordBytes;
		
	vkCmdCopyBuffer(uploadCmd, colStaging.buffer, vertexColGPU.buffer, 1, &ccopy);
		
	lut::buffer_barrier(uploadCmd, vertexColGPU.buffer,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
		VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT
		);
		
	if(auto const res = vkEndCommandBuffer(uploadCmd); VK_SUCCESS != res)
	{
		throw lut::Error("Ending command buffer recording\n"
		"vkEndCommandBuffer() returned {}", lut::to_string(res)
		);
	}

	// Submit transfer commands
	VkCommandBufferSubmitInfo submit[1]{};
	submit[0].sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
	submit[0].commandBuffer = uploadCmd;
		
	VkSubmitInfo2 submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
	submitInfo.commandBufferInfoCount = 1;
	submitInfo.pCommandBufferInfos = submit;


	if(auto const res = vkQueueSubmit2(aContext.graphicsQueue, 1, &submitInfo, 
	uploadComplete.handle); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to submit command buffer to queue\n"
		"vkQueueSubmit2() returned {}", lut::to_string(res)
		);
		}
			
	// Wait for commands to finish before we destroy the temporary resources required for the transfers (staging
	// buffers, command pool, ...)
	//
	// The code doesn’t destroy the resources implicitly – the resources are destroyed by the destructors of the
	// labut2 wrappers for the various objects once we leave the function’s scope.
	if(auto const res = vkWaitForFences(aContext.device, 1, &uploadComplete.handle, 
		VK_TRUE, std::numeric_limits<std::uint64_t>::max()); VK_SUCCESS != res)
	{
		throw lut::Error("Waiting for upload to complete\n"
		"vkWaitForFences() returned {}", lut::to_string(res)
		);
	}

	return TempleMesh{
		aMeshData.materialId,
		std::move(vertexIndexGPU),
		std::move(vertexPosGPU),
		std::move(vertexNormGPU),
		std::move(vertexColGPU),
		static_cast<std::uint32_t>(aMeshData.indices.size())
	};
}
