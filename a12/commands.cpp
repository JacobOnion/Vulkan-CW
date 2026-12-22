#include "commands.hpp"
#include <GLFW/glfw3.h>

void record_commands(
    VkCommandBuffer aCmdBuff,
    FrameTargets aTargets,
    SceneContext aContext,
    std::vector<RenderItem> const& aOpaque,
    std::vector<RenderItem> const& aTransparent,
	RenderVariants aVariants)
{
    // Begin recording commands
		VkCommandBufferBeginInfo begInfo{};
		begInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		begInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
		begInfo.pInheritanceInfo = nullptr;

		if( auto const res = vkBeginCommandBuffer( aCmdBuff, &begInfo ); VK_SUCCESS != res )
		{
			throw lut::Error( "Unable to begin recording command buffer\n"
				"vkBeginCommandBuffer() returned {}", lut::to_string(res)
			);
		}
		
		// Upload debug view
		if (aVariants.debugView != 0)
			vkCmdPushConstants(aCmdBuff, aContext.pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(aVariants.debugView), &aVariants.debugView);

		static_assert(sizeof(SceneUniform) == sizeof(aContext.uniform));

		// Upload scene uniforms
		lut::buffer_barrier( aCmdBuff, aContext.sceneUBO,
			VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT,
			VK_ACCESS_2_UNIFORM_READ_BIT,
			VK_PIPELINE_STAGE_2_CLEAR_BIT,// vkCmdUpdateBuffer() is a ”clear command”
			VK_ACCESS_2_TRANSFER_WRITE_BIT
		);
		
		vkCmdUpdateBuffer( aCmdBuff, aContext.sceneUBO, 0, sizeof(aContext.uniform), & aContext.uniform );

		
		lut::buffer_barrier( aCmdBuff, aContext.sceneUBO,
			VK_PIPELINE_STAGE_2_CLEAR_BIT,
			VK_ACCESS_2_TRANSFER_WRITE_BIT,
			VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
			VK_ACCESS_2_UNIFORM_READ_BIT
		);

		// Barrier: Ensure the attachment images are in the right layout
		lut::image_barrier( aCmdBuff, aTargets.preRenderColor.image,
			VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
			VK_ACCESS_2_NONE,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
		);
		lut::image_barrier(aCmdBuff, aTargets.normals.image,
			VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
			VK_ACCESS_2_NONE,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
		);
		lut::image_barrier(aCmdBuff, aTargets.materials.image,
			VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
			VK_ACCESS_2_NONE,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
		);

		// Same for depth buffer
		lut::image_barrier( aCmdBuff, aTargets.depth.image,
		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | 
		VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_UNDEFINED,

		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | 
		VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | 
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,

		VkImageSubresourceRange{ VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 }
		);


		// Begin rendering

		VkRenderingAttachmentInfo colorAttach[3]{};
		VkImageView views[3] = { aTargets.preRenderColor.view, aTargets.normals.view, aTargets.materials.view };

		for (int i = 0; i < 3; ++i)
		{
			colorAttach[i].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
			colorAttach[i].imageView = views[i];
			colorAttach[i].imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
			colorAttach[i].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
			colorAttach[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
			colorAttach[i].clearValue.color.float32[0] = 0.1f;
			colorAttach[i].clearValue.color.float32[1] = 0.1f;
			colorAttach[i].clearValue.color.float32[2] = 0.1f;
			colorAttach[i].clearValue.color.float32[3] = 1.f;
		}

		VkRenderingAttachmentInfo depthAttach{};
		depthAttach.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
		depthAttach.imageView = aTargets.depth.view;
		depthAttach.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
		depthAttach.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		depthAttach.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		depthAttach.clearValue.depthStencil.depth = 1.f;
	
		VkRenderingInfo renderInfo{};
		renderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
		renderInfo.layerCount = 1;
		renderInfo.renderArea.offset = VkOffset2D{ 0, 0 };
		renderInfo.renderArea.extent = VkExtent2D{ aTargets.extent.width, aTargets.extent.height };
		renderInfo.colorAttachmentCount = 3;
		renderInfo.pColorAttachments = colorAttach;
		renderInfo.pDepthAttachment = &depthAttach;
	
		vkCmdBeginRendering( aCmdBuff, &renderInfo );


		// Begin drawing with our graphics pipeline
        for (auto item : aOpaque)
        {
            vkCmdBindPipeline( aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, item.pipe ); // Change later
            
            vkCmdBindDescriptorSets( aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout, 
                0, 1, &aContext.sceneDescriptors, 0, nullptr );

            vkCmdBindDescriptorSets( aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout, 
                1, 1, &item.itemDescriptors, 0, nullptr );

            VkBuffer buffers[3] = {item.pos, item.norm, item.tex};
            VkDeviceSize offset[3]{};

            vkCmdBindVertexBuffers (aCmdBuff, 0, 3, buffers, offset);
			vkCmdBindIndexBuffer( aCmdBuff, item.index, 0, VK_INDEX_TYPE_UINT32);

            //vkCmdDraw( aCmdBuff, item.vertCount, 1, 0, 0);
			vkCmdDrawIndexed(aCmdBuff, item.vertCount, 1, 0, 0, 0);
        }

		// Draw sprite
        for (auto item : aTransparent)
        {
            vkCmdBindPipeline( aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, item.pipe);

			vkCmdBindDescriptorSets( aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout, 
                0, 1, &aContext.sceneDescriptors, 0, nullptr );


            vkCmdBindDescriptorSets( aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout, 
                1, 1, &item.itemDescriptors, 0, nullptr );

            VkBuffer buffers[3] = { item.pos, item.norm, item.tex };
            VkDeviceSize offsets[3]{};

            vkCmdBindVertexBuffers( aCmdBuff, 0, 3, buffers, offsets );

			vkCmdBindIndexBuffer( aCmdBuff, item.index, 0, VK_INDEX_TYPE_UINT32);

            //vkCmdDraw( aCmdBuff, item.vertCount, 1, 0, 0);
			vkCmdDrawIndexed(aCmdBuff, item.vertCount, 1, 0, 0, 0);        
		}
	
		// End rendering
		vkCmdEndRendering( aCmdBuff );
		
		// Transition the images to shader read-only layout for the next pass
		lut::image_barrier( aCmdBuff, aTargets.preRenderColor.image,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
			VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		);
		lut::image_barrier(aCmdBuff, aTargets.normals.image,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
			VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		);
		lut::image_barrier(aCmdBuff, aTargets.materials.image,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
			VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		);

		lut::image_barrier(aCmdBuff, aTargets.depth.image,
			VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
			VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, // maybe change to DEPTH_FORMAT?
			VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
			VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VkImageSubresourceRange{ VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 }
		);


		lut::image_barrier( aCmdBuff, aTargets.color.image,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,  // changed from VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT
		VK_ACCESS_2_NONE,
		VK_IMAGE_LAYOUT_UNDEFINED,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
		);

		
		// Upload debug view
		//if (aVariants.mosaic)
		vkCmdPushConstants(aCmdBuff, aContext.fullscreenPipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(aVariants.mosaic), &aVariants.mosaic);

		glm::vec2 resolution = glm::vec2(aTargets.extent.width, aTargets.extent.height);	
		vkCmdPushConstants(aCmdBuff, aContext.fullscreenPipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 8, sizeof(resolution), &resolution);


		// Begin second pass

		// Upload scene uniforms
		lut::buffer_barrier(aCmdBuff, aContext.sceneUBO,
			VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT,
			VK_ACCESS_2_UNIFORM_READ_BIT,
			VK_PIPELINE_STAGE_2_CLEAR_BIT,// vkCmdUpdateBuffer() is a ”clear command”
			VK_ACCESS_2_TRANSFER_WRITE_BIT
		);

		vkCmdUpdateBuffer(aCmdBuff, aContext.sceneUBO, 0, sizeof(aContext.uniform), &aContext.uniform);


		lut::buffer_barrier(aCmdBuff, aContext.sceneUBO,
			VK_PIPELINE_STAGE_2_CLEAR_BIT,
			VK_ACCESS_2_TRANSFER_WRITE_BIT,
			VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
			VK_ACCESS_2_UNIFORM_READ_BIT
		);


		VkRenderingAttachmentInfo sceneColor[1]{};
		sceneColor[0].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
		sceneColor[0].imageView = aTargets.color.view;
		sceneColor[0].imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
		sceneColor[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		sceneColor[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		sceneColor[0].clearValue.color.float32[0] = 0.1f;
		sceneColor[0].clearValue.color.float32[1] = 0.1f;
		sceneColor[0].clearValue.color.float32[2] = 0.1f;
		sceneColor[0].clearValue.color.float32[3] = 1.f;

		VkRenderingInfo postProcessingRenderInfo{};
		postProcessingRenderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
		postProcessingRenderInfo.layerCount = 1;
		postProcessingRenderInfo.renderArea.offset = VkOffset2D{ 0, 0 };
		postProcessingRenderInfo.renderArea.extent = VkExtent2D{ aTargets.extent.width, aTargets.extent.height };
		postProcessingRenderInfo.colorAttachmentCount = 1;
		postProcessingRenderInfo.pColorAttachments = sceneColor;
		//postProcessingRenderInfo.pDepthAttachment = &depthAttach; // MAYBE REMOVE SINCE DEPTH IMAGE IS NOW READ ONLY SHADER

		vkCmdBeginRendering( aCmdBuff, &postProcessingRenderInfo );

		vkCmdBindPipeline( aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.fullscreenPipe );
		
		vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.fullscreenPipelineLayout,
			0, 1, &aContext.sceneDescriptors, 0, nullptr);
		
		vkCmdBindDescriptorSets( aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS,
			aContext.fullscreenPipelineLayout, 1, 1,
			&aContext.fullscreenDescriptors, 0, nullptr );

		// Draw fullscreen triangle
		vkCmdDraw( aCmdBuff, 3, 1, 0, 0 );
	
		// End rendering
		vkCmdEndRendering( aCmdBuff );

		// wait for final image to be in a format we can present to the screen
		lut::image_barrier( aCmdBuff, aTargets.color.image,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, // changed from VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT
		VK_ACCESS_2_NONE,
		VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
		);


		// End command recording
		if ( auto const res = vkEndCommandBuffer( aCmdBuff ); VK_SUCCESS != res )
		{
			throw lut::Error( "Unable to end recording command buffer\n"
			"vkEndCommandBuffer() returned {}", lut::to_string(res)
			);
		}
}




void record_debug_commands(
	VkCommandBuffer aCmdBuff,
	FrameTargets aTargets,
	SceneContext aContext,
	std::vector<RenderItem> const& aOpaque,
	std::vector<RenderItem> const& aTransparent,
	RenderVariants aVariants)
{
	// Begin recording commands
	VkCommandBufferBeginInfo begInfo{};
	begInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	begInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	begInfo.pInheritanceInfo = nullptr;

	if (auto const res = vkBeginCommandBuffer(aCmdBuff, &begInfo); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to begin recording command buffer\n"
			"vkBeginCommandBuffer() returned {}", lut::to_string(res)
		);
	}

	// Upload debug view
	if (aVariants.debugView != 0)
		vkCmdPushConstants(aCmdBuff, aContext.pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(aVariants.debugView), &aVariants.debugView);

	static_assert(sizeof(SceneUniform) == sizeof(aContext.uniform));

	// Upload scene uniforms
	lut::buffer_barrier(aCmdBuff, aContext.sceneUBO,
		VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, // changed
		VK_ACCESS_2_UNIFORM_READ_BIT,
		VK_PIPELINE_STAGE_2_CLEAR_BIT,// vkCmdUpdateBuffer() is a ”clear command”
		VK_ACCESS_2_TRANSFER_WRITE_BIT
	);

	vkCmdUpdateBuffer(aCmdBuff, aContext.sceneUBO, 0, sizeof(aContext.uniform), &aContext.uniform);


	lut::buffer_barrier(aCmdBuff, aContext.sceneUBO,
		VK_PIPELINE_STAGE_2_CLEAR_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, // changed
		VK_ACCESS_2_UNIFORM_READ_BIT
	);

	// Barrier: Ensure the color attachment image is in the right layout
	lut::image_barrier(aCmdBuff, aTargets.color.image,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_2_NONE,
		VK_IMAGE_LAYOUT_UNDEFINED,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
	);

	// Same for depth buffer
	lut::image_barrier(aCmdBuff, aTargets.depth.image,
		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
		VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_UNDEFINED,

		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
		VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,

		VkImageSubresourceRange{ VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 }
	);


	// Begin rendering
	VkRenderingAttachmentInfo colorAttach[1]{};
	colorAttach[0].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	colorAttach[0].imageView = aTargets.color.view;
	colorAttach[0].imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
	colorAttach[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttach[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttach[0].clearValue.color.float32[0] = 0.1f;
	colorAttach[0].clearValue.color.float32[1] = 0.1f;
	colorAttach[0].clearValue.color.float32[2] = 0.1f;
	colorAttach[0].clearValue.color.float32[3] = 1.f;

	VkRenderingAttachmentInfo depthAttach{};
	depthAttach.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depthAttach.imageView = aTargets.depth.view;
	depthAttach.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
	depthAttach.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	depthAttach.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	depthAttach.clearValue.depthStencil.depth = 1.f;

	VkRenderingInfo renderInfo{};
	renderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	renderInfo.layerCount = 1;
	renderInfo.renderArea.offset = VkOffset2D{ 0, 0 };
	renderInfo.renderArea.extent = VkExtent2D{ aTargets.extent.width, aTargets.extent.height };
	renderInfo.colorAttachmentCount = 1;
	renderInfo.pColorAttachments = colorAttach;
	renderInfo.pDepthAttachment = &depthAttach;

	vkCmdBeginRendering(aCmdBuff, &renderInfo);


	// Begin drawing with our graphics pipeline
	for (auto item : aOpaque)
	{
		vkCmdBindPipeline(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, item.pipe); // Change later

		vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout,
			0, 1, &aContext.sceneDescriptors, 0, nullptr);

		vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout,
			1, 1, &item.itemDescriptors, 0, nullptr);

		VkBuffer buffers[3] = { item.pos, item.norm, item.tex };
		VkDeviceSize offset[3]{};

		vkCmdBindVertexBuffers(aCmdBuff, 0, 3, buffers, offset);
		vkCmdBindIndexBuffer(aCmdBuff, item.index, 0, VK_INDEX_TYPE_UINT32);

		//vkCmdDraw( aCmdBuff, item.vertCount, 1, 0, 0);
		vkCmdDrawIndexed(aCmdBuff, item.vertCount, 1, 0, 0, 0);
	}

	// Draw sprite
	for (auto item : aTransparent)
	{
		vkCmdBindPipeline(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, item.pipe);

		vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout,
			0, 1, &aContext.sceneDescriptors, 0, nullptr);


		vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout,
			1, 1, &item.itemDescriptors, 0, nullptr);

		VkBuffer buffers[3] = { item.pos, item.norm, item.tex };
		VkDeviceSize offsets[3]{};

		vkCmdBindVertexBuffers(aCmdBuff, 0, 3, buffers, offsets);

		vkCmdBindIndexBuffer(aCmdBuff, item.index, 0, VK_INDEX_TYPE_UINT32);

		//vkCmdDraw( aCmdBuff, item.vertCount, 1, 0, 0);
		vkCmdDrawIndexed(aCmdBuff, item.vertCount, 1, 0, 0, 0);
	}


	// Draw a triangle = three vertices
	//vkCmdDraw( aCmdBuff, 3, 1, 0, 0 );

	// End rendering
	vkCmdEndRendering(aCmdBuff);


	// wait for final image to be in a format we can present to the screen
	lut::image_barrier(aCmdBuff, aTargets.color.image,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, // changed from VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT
		VK_ACCESS_2_NONE,
		VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
	);

	// Copy image to our download buffer
	// VkImageSubresourceLayers layers{};
	// layers.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	// layers.mipLevel = 0;
	// layers.baseArrayLayer = 0;
	// layers.layerCount = 1;


	// End command recording
	if (auto const res = vkEndCommandBuffer(aCmdBuff); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to end recording command buffer\n"
			"vkEndCommandBuffer() returned {}", lut::to_string(res)
		);
	}
}




void record_overdraw_commands(
	VkCommandBuffer aCmdBuff,
	FrameTargets aTargets,
	SceneContext aContext,
	std::vector<RenderItem> const& aOpaque,
	std::vector<RenderItem> const& aTransparent,
	RenderVariants aVariants)
{
	// Begin recording commands
	VkCommandBufferBeginInfo begInfo{};
	begInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	begInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	begInfo.pInheritanceInfo = nullptr;

	if (auto const res = vkBeginCommandBuffer(aCmdBuff, &begInfo); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to begin recording command buffer\n"
			"vkBeginCommandBuffer() returned {}", lut::to_string(res)
		);
	}


	// Upload debug view (could remove later)
	//vkCmdPushConstants(aCmdBuff, aContext.pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(aVariants.debugView), &aVariants.debugView);


	static_assert(sizeof(SceneUniform) == sizeof(aContext.uniform));

	// Upload scene uniforms
	lut::buffer_barrier(aCmdBuff, aContext.sceneUBO,
		VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT,
		VK_ACCESS_2_UNIFORM_READ_BIT,
		VK_PIPELINE_STAGE_2_CLEAR_BIT,// vkCmdUpdateBuffer() is a ”clear command”
		VK_ACCESS_2_TRANSFER_WRITE_BIT
	);

	vkCmdUpdateBuffer(aCmdBuff, aContext.sceneUBO, 0, sizeof(aContext.uniform), &aContext.uniform);


	lut::buffer_barrier(aCmdBuff, aContext.sceneUBO,
		VK_PIPELINE_STAGE_2_CLEAR_BIT,
		VK_ACCESS_2_TRANSFER_WRITE_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
		VK_ACCESS_2_UNIFORM_READ_BIT
	);


	// Barrier: Ensure the attachment images are in the right layout
	lut::image_barrier(aCmdBuff, aTargets.drawCount.image,
		VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
		VK_ACCESS_2_NONE,
		VK_IMAGE_LAYOUT_UNDEFINED,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
	);

	// Same for depth buffer
	lut::image_barrier(aCmdBuff, aTargets.depth.image,
		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
		VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_UNDEFINED,

		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
		VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,

		VkImageSubresourceRange{ VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 }
	);


	// Begin rendering

	VkRenderingAttachmentInfo colorAttach{};

		colorAttach.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
		colorAttach.imageView = aTargets.drawCount.view;
		colorAttach.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
		colorAttach.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		colorAttach.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		colorAttach.clearValue.color.float32[0] = 0.f;
		colorAttach.clearValue.color.float32[1] = 0.f;
		colorAttach.clearValue.color.float32[2] = 0.f;


	VkRenderingAttachmentInfo depthAttach{};
	depthAttach.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depthAttach.imageView = aTargets.depth.view;
	depthAttach.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
	depthAttach.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	depthAttach.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	depthAttach.clearValue.depthStencil.depth = 1.f;

	VkRenderingInfo renderInfo{};
	renderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	renderInfo.layerCount = 1;
	renderInfo.renderArea.offset = VkOffset2D{ 0, 0 };
	renderInfo.renderArea.extent = VkExtent2D{ aTargets.extent.width, aTargets.extent.height };
	renderInfo.colorAttachmentCount = 1;
	renderInfo.pColorAttachments = &colorAttach;
	renderInfo.pDepthAttachment = &depthAttach;


	vkCmdBeginRendering(aCmdBuff, &renderInfo);


	// Begin drawing with our graphics pipeline
	for (auto item : aOpaque)
	{
		vkCmdBindPipeline(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, item.pipe); // Change later

		vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout,
			0, 1, &aContext.sceneDescriptors, 0, nullptr);

		vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout,
			1, 1, &item.itemDescriptors, 0, nullptr);

		VkBuffer buffers[3] = { item.pos, item.norm, item.tex };
		VkDeviceSize offset[3]{};

		vkCmdBindVertexBuffers(aCmdBuff, 0, 3, buffers, offset);
		vkCmdBindIndexBuffer(aCmdBuff, item.index, 0, VK_INDEX_TYPE_UINT32);

		//vkCmdDraw( aCmdBuff, item.vertCount, 1, 0, 0);
		vkCmdDrawIndexed(aCmdBuff, item.vertCount, 1, 0, 0, 0);
	}

	// Draw sprite
	for (auto item : aTransparent)
	{
		vkCmdBindPipeline(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, item.pipe); // move out of loop

		vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout,
			0, 1, &aContext.sceneDescriptors, 0, nullptr);


		vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.pipelineLayout,
			1, 1, &item.itemDescriptors, 0, nullptr);

		VkBuffer buffers[3] = { item.pos, item.norm, item.tex };
		VkDeviceSize offsets[3]{};

		vkCmdBindVertexBuffers(aCmdBuff, 0, 3, buffers, offsets);

		vkCmdBindIndexBuffer(aCmdBuff, item.index, 0, VK_INDEX_TYPE_UINT32);

		//vkCmdDraw( aCmdBuff, item.vertCount, 1, 0, 0);
		vkCmdDrawIndexed(aCmdBuff, item.vertCount, 1, 0, 0, 0);
	}

	// End rendering
	vkCmdEndRendering(aCmdBuff);

	// Transition the images to shader read-only layout for the next pass
	lut::image_barrier(aCmdBuff, aTargets.drawCount.image,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
		VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
		VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
	);

	lut::image_barrier(aCmdBuff, aTargets.depth.image,
		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, // maybe change to DEPTH_FORMAT?
		VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
		VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
		VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		VkImageSubresourceRange{ VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 }
	);


	lut::image_barrier(aCmdBuff, aTargets.color.image,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,  // changed from VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT
		VK_ACCESS_2_NONE,
		VK_IMAGE_LAYOUT_UNDEFINED,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
	);


	// Upload debug view
	//if (aVariants.mosaic)
	//vkCmdPushConstants(aCmdBuff, aContext.fullscreenPipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(aVariants.mosaic), &aVariants.mosaic);

	//glm::vec2 resolution = glm::vec2(aTargets.extent.width, aTargets.extent.height);
	//vkCmdPushConstants(aCmdBuff, aContext.fullscreenPipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 8, sizeof(resolution), &resolution);


	// Begin second pass


	VkRenderingAttachmentInfo sceneColor[1]{};
	sceneColor[0].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	sceneColor[0].imageView = aTargets.color.view;
	sceneColor[0].imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
	sceneColor[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	sceneColor[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	sceneColor[0].clearValue.color.float32[0] = 0.1f;
	sceneColor[0].clearValue.color.float32[1] = 0.1f;
	sceneColor[0].clearValue.color.float32[2] = 0.1f;
	sceneColor[0].clearValue.color.float32[3] = 1.f;

	VkRenderingInfo postProcessingRenderInfo{};
	postProcessingRenderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	postProcessingRenderInfo.layerCount = 1;
	postProcessingRenderInfo.renderArea.offset = VkOffset2D{ 0, 0 };
	postProcessingRenderInfo.renderArea.extent = VkExtent2D{ aTargets.extent.width, aTargets.extent.height };
	postProcessingRenderInfo.colorAttachmentCount = 1;
	postProcessingRenderInfo.pColorAttachments = sceneColor;
	//postProcessingRenderInfo.pDepthAttachment = &depthAttach; // MAYBE REMOVE SINCE DEPTH IMAGE IS NOW READ ONLY SHADER

	vkCmdBeginRendering(aCmdBuff, &postProcessingRenderInfo);

	vkCmdBindPipeline(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.fullscreenPipe);

	vkCmdBindDescriptorSets(aCmdBuff, VK_PIPELINE_BIND_POINT_GRAPHICS, aContext.fullscreenPipelineLayout,
		0, 1, &aContext.fullscreenDescriptors, 0, nullptr);  

	// Draw fullscreen triangle
	vkCmdDraw(aCmdBuff, 3, 1, 0, 0);

	// End rendering
	vkCmdEndRendering(aCmdBuff);

	// wait for final image to be in a format we can present to the screen
	lut::image_barrier(aCmdBuff, aTargets.color.image,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, // changed from VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT
		VK_ACCESS_2_NONE,
		VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
	);


	// End command recording
	if (auto const res = vkEndCommandBuffer(aCmdBuff); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to end recording command buffer\n"
			"vkEndCommandBuffer() returned {}", lut::to_string(res)
		);
	}
}






void submit_commands( lut::VulkanContext const& aContext, VkCommandBuffer aCmdBuff, VkFence aFence, VkSemaphore aWaitSemaphore, VkSemaphore aSignalSemaphore )
	{
		VkSemaphoreSubmitInfo wait[1]{};
		wait[0].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
		wait[0].semaphore = aWaitSemaphore;
		wait[0].stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

		VkSemaphoreSubmitInfo signal[1]{};
		signal[0].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
		signal[0].semaphore = aSignalSemaphore;
		signal[0].stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;


		VkCommandBufferSubmitInfo submit[1]{};
		submit[0].sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
		submit[0].commandBuffer = aCmdBuff;
		
		VkSubmitInfo2 submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
		submitInfo.waitSemaphoreInfoCount = 1;
		submitInfo.pWaitSemaphoreInfos = wait;
		submitInfo.commandBufferInfoCount = 1;
		submitInfo.pCommandBufferInfos = submit;
		submitInfo.signalSemaphoreInfoCount = 1;
		submitInfo.pSignalSemaphoreInfos = signal;
		
		if( auto const res = vkQueueSubmit2( aContext.graphicsQueue, 1, &submitInfo, aFence 
		); VK_SUCCESS != res )
		{
			throw lut::Error( "Unable to submit command buffer to queue\n"
			 "vkQueueSubmit2() returned {}", lut::to_string(res)
			);
		}
	}