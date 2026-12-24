#include "pipeline.hpp"

lut::PipelineLayout create_pipeline_layout( lut::VulkanContext const& aContext,
     VkDescriptorSetLayout aSceneLayout,
     VkDescriptorSetLayout aObjectLayout)
{
    VkDescriptorSetLayout layouts[] = {
		 // Order must match the set = N in the shaders
		 aSceneLayout, // set 0
		 aObjectLayout
		};
	
		VkPipelineLayoutCreateInfo layoutInfo{};
		layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		layoutInfo.setLayoutCount = sizeof(layouts)/sizeof(layouts[0]); // updated!
		layoutInfo.pSetLayouts = layouts; // updated!
		layoutInfo.pushConstantRangeCount = 0;
		layoutInfo.pPushConstantRanges = nullptr;
		
		VkPipelineLayout layout = VK_NULL_HANDLE;
		if( auto const res = vkCreatePipelineLayout( aContext.device, &layoutInfo, nullptr, 
			&layout ); VK_SUCCESS != res )
		{
		 throw lut::Error( "Unable to create pipeline layout\n"
		  "vkCreatePipelineLayout() returned {}", lut::to_string(res)
		 );
		}
		
		return lut::PipelineLayout( aContext.device, layout );
}


lut::PipelineLayout create_debug_pipeline_layout( lut::VulkanContext const& aContext,
     VkDescriptorSetLayout aSceneLayout,
     VkDescriptorSetLayout aObjectLayout)
{
    VkDescriptorSetLayout layouts[] = {
		 // Order must match the set = N in the shaders
		 aSceneLayout, // set 0
		 aObjectLayout
		};

		VkPushConstantRange pushConstantRange{};
		pushConstantRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		pushConstantRange.offset = 0;
		pushConstantRange.size = sizeof(uint32_t);
	
		VkPipelineLayoutCreateInfo layoutInfo{};
		layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		layoutInfo.setLayoutCount = sizeof(layouts)/sizeof(layouts[0]); // updated!
		layoutInfo.pSetLayouts = layouts; // updated!
		layoutInfo.pushConstantRangeCount = 1;
		layoutInfo.pPushConstantRanges = &pushConstantRange;
		
		VkPipelineLayout layout = VK_NULL_HANDLE;
		if( auto const res = vkCreatePipelineLayout( aContext.device, &layoutInfo, nullptr, 
			&layout ); VK_SUCCESS != res )
		{
		 throw lut::Error( "Unable to create pipeline layout\n"
		  "vkCreatePipelineLayout() returned {}", lut::to_string(res)
		 );
		}
		
		return lut::PipelineLayout( aContext.device, layout );
}



lut::PipelineLayout create_post_processing_pipeline_layout( lut::VulkanContext const& aContext,
	 VkDescriptorSetLayout aSceneLayout,
     VkDescriptorSetLayout aFullscreenLayout )
{
	VkDescriptorSetLayout layouts[2] = { aSceneLayout, aFullscreenLayout };

	VkPushConstantRange pushConstantRange {};
		pushConstantRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		pushConstantRange.offset = 0;
		pushConstantRange.size = 16;

	VkPipelineLayoutCreateInfo layoutInfo{};
	layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	layoutInfo.setLayoutCount = sizeof(layouts) / sizeof(layouts[0]);
	layoutInfo.pSetLayouts = layouts;
	layoutInfo.pushConstantRangeCount = 1;
	layoutInfo.pPushConstantRanges = &pushConstantRange;

	VkPipelineLayout layout = VK_NULL_HANDLE;
	if( auto const res = vkCreatePipelineLayout( aContext.device, &layoutInfo, nullptr, &layout ); VK_SUCCESS != res )
		throw lut::Error( "Unable to create post-processing pipeline layout\n"
			"vkCreatePipelineLayout() returned {}", lut::to_string(res) );

	return lut::PipelineLayout( aContext.device, layout );
}

// overdraw visualisation pipeline layout
lut::PipelineLayout create_overdraw_pipeline_layout(lut::VulkanContext const& aContext,
	VkDescriptorSetLayout aFullscreenLayout)
{
	VkDescriptorSetLayout layouts =  { aFullscreenLayout };


	VkPipelineLayoutCreateInfo layoutInfo{};
	layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	layoutInfo.setLayoutCount = 1;
	layoutInfo.pSetLayouts = &layouts;
	layoutInfo.pushConstantRangeCount = 0;

	VkPipelineLayout layout = VK_NULL_HANDLE;
	if (auto const res = vkCreatePipelineLayout(aContext.device, &layoutInfo, nullptr, &layout); VK_SUCCESS != res)
		throw lut::Error("Unable to create overdraw pipeline layout\n"
			"vkCreatePipelineLayout() returned {}", lut::to_string(res));

	return lut::PipelineLayout(aContext.device, layout);
}



lut::Pipeline create_pipeline( lut::VulkanWindow const& aWindow,
     VkPipelineLayout aPipelineLayout )
{
    // Load shader code
		// For this example, we only use the vertex and fragment shaders. Other shader stages (geometry, tessellation)
		// aren’t needed here, and as such we omit them.
		//
		// This uses a Vulkan 1.4 feature (from VK KHR maintenance5), which allows us to skip the VkShaderModule
		// creation and instead directly pass SPIR-V code to the pipeline creation.
		auto const vertSpirV = lut::load_file_u32( cfg::kVertShaderPath );
		auto const fragSpirV = lut::load_file_u32( cfg::kFragShaderPath );

		VkShaderModuleCreateInfo code[2]{};
		code[0].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		code[0].codeSize = vertSpirV.size()*sizeof(std::uint32_t);
		code[0].pCode = vertSpirV.data();
	
		code[1].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		code[1].codeSize = fragSpirV.size()*sizeof(std::uint32_t);
		code[1].pCode = fragSpirV.data();


		// Define shader stages in the pipeline
		VkPipelineShaderStageCreateInfo stages[2]{};
		stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
		stages[0].pName = "main";
		stages[0].pNext = &code[0];

		stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		stages[1].pName = "main";
		stages[1].pNext = &code[1];


		// Depth stencil creation
		VkPipelineDepthStencilStateCreateInfo depthInfo{};
		depthInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		depthInfo.depthTestEnable = VK_TRUE;
		depthInfo.depthWriteEnable = VK_TRUE;
		depthInfo.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
		depthInfo.minDepthBounds = 0.f;
		depthInfo.maxDepthBounds = 1.f;


		VkPipelineVertexInputStateCreateInfo inputInfo{};
		inputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

		VkVertexInputBindingDescription vertexInputs[3]{};
		vertexInputs[0].binding = 0;
		vertexInputs[0].stride = sizeof(float)*3;
		vertexInputs[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

		vertexInputs[1].binding = 1;
		vertexInputs[1].stride = sizeof(float)*3;
		vertexInputs[1].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
		
		vertexInputs[2].binding = 2;
		vertexInputs[2].stride = sizeof(float)*2;
		vertexInputs[2].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;


		VkVertexInputAttributeDescription vertexAttributes[3]{};
		vertexAttributes[0].binding = 0; // must match binding above
		vertexAttributes[0].location = 0; // must match shader
		vertexAttributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
		vertexAttributes[0].offset = 0;
		
		vertexAttributes[1].binding = 1; // must match binding above
		vertexAttributes[1].location = 1; // must match shader
		vertexAttributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
		vertexAttributes[1].offset = 0;

		vertexAttributes[2].binding = 2; // must match binding above
		vertexAttributes[2].location = 2; // must match shader
		vertexAttributes[2].format = VK_FORMAT_R32G32_SFLOAT;
		vertexAttributes[2].offset = 0;


		inputInfo.vertexBindingDescriptionCount = 3; // number of vertexInputs above
		inputInfo.pVertexBindingDescriptions = vertexInputs;
		inputInfo.vertexAttributeDescriptionCount = 3; // number of vertexAttributes above
		inputInfo.pVertexAttributeDescriptions = vertexAttributes;


		// Define which primitive (point, line, triangle, ...) the input is assembled into for rasterization.
		VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};
		assemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		assemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		assemblyInfo.primitiveRestartEnable = VK_FALSE;

		// Define viewport and scissor regions
		VkViewport viewport{};
		viewport.x = 0.f;
		viewport.y = 0.f;
		viewport.width = float(aWindow.swapchainExtent.width);
		viewport.height = float(aWindow.swapchainExtent.height);
		viewport.minDepth = 0.f;
		viewport.maxDepth = 1.f;

		VkRect2D scissor{};
		scissor.offset = VkOffset2D{ 0, 0 };
		scissor.extent = VkExtent2D{ aWindow.swapchainExtent.width, aWindow.swapchainExtent.height };

		VkPipelineViewportStateCreateInfo viewportInfo{};
		viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportInfo.viewportCount = 1;
		viewportInfo.pViewports = &viewport;
		viewportInfo.scissorCount = 1;
		viewportInfo.pScissors = &scissor;

		// Define rasterization options
		VkPipelineRasterizationStateCreateInfo rasterInfo{};
		rasterInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterInfo.depthClampEnable = VK_FALSE;
		rasterInfo.rasterizerDiscardEnable = VK_FALSE;
		rasterInfo.polygonMode = VK_POLYGON_MODE_FILL;
		rasterInfo.cullMode = VK_CULL_MODE_BACK_BIT;
		rasterInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
		rasterInfo.depthBiasEnable = VK_FALSE;
		rasterInfo.lineWidth = 1.f; // required

		// Define multisampling state
		VkPipelineMultisampleStateCreateInfo samplingInfo{};
		samplingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		samplingInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

		// We define one blend state per color attachment - this example uses a single color attachment, so we only
		// need one. Right now, we don’t do any blending, so we can ignore most of the members.
		VkPipelineColorBlendAttachmentState blendStates[3]{}; // added for G buffer
		for (int i = 0; i < 3; ++i)
		{
			blendStates[i].blendEnable = VK_FALSE;
			blendStates[i].colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
		}
		VkPipelineColorBlendStateCreateInfo blendInfo{};
		blendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		blendInfo.logicOpEnable = VK_FALSE;
		blendInfo.attachmentCount = 3; // 3 now
		blendInfo.pAttachments = blendStates;

		// Pipeline rendering info
		// This is related to dynamic rendering (core in Vulkan 1.3)
		VkPipelineRenderingCreateInfo renderingInfo{};
		renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

		VkFormat const colorFormats[3] = { VK_FORMAT_R16G16B16A16_SFLOAT, VK_FORMAT_R16G16_SNORM, VK_FORMAT_R8G8_UNORM};  // maybe??
		renderingInfo.colorAttachmentCount = 3; // changing this for G buffer
		renderingInfo.pColorAttachmentFormats = colorFormats;

		renderingInfo.depthAttachmentFormat = cfg::kDepthFormat;


		// Create pipeline
		VkGraphicsPipelineCreateInfo pipeInfo{};
		pipeInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		pipeInfo.pNext = &renderingInfo; // IMPORTANT! Don’t forget!

		pipeInfo.stageCount = 2; // vertex + fragment stages
		pipeInfo.pStages = stages;

		pipeInfo.pVertexInputState = &inputInfo;
		pipeInfo.pInputAssemblyState = &assemblyInfo;
		pipeInfo.pTessellationState = nullptr; // no tessellation
		pipeInfo.pViewportState = &viewportInfo;
		pipeInfo.pRasterizationState = &rasterInfo;
		pipeInfo.pMultisampleState = &samplingInfo;
		pipeInfo.pDepthStencilState = &depthInfo;
		pipeInfo.pColorBlendState = &blendInfo;
		pipeInfo.pDynamicState = nullptr; // no dynamic states

		pipeInfo.layout = aPipelineLayout;

		VkPipeline pipe = VK_NULL_HANDLE;
		if ( auto const res = vkCreateGraphicsPipelines( aWindow.device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &pipe ); VK_SUCCESS != res )
		{
			throw lut::Error( "Unable to create graphics pipeline\n"
			"vkCreateGraphicsPipelines() returned {}", lut::to_string(res)
			);
		}
    return lut::Pipeline( aWindow.device, pipe ); // changed from context to window
}



lut::Pipeline create_debug_pipeline( lut::VulkanWindow const& aWindow,
     VkPipelineLayout aPipelineLayout )
{
    // Load shader code
		// For this example, we only use the vertex and fragment shaders. Other shader stages (geometry, tessellation)
		// aren’t needed here, and as such we omit them.
		//
		// This uses a Vulkan 1.4 feature (from VK KHR maintenance5), which allows us to skip the VkShaderModule
		// creation and instead directly pass SPIR-V code to the pipeline creation.
		auto const vertSpirV = lut::load_file_u32( cfg::kVertShaderPath );
		auto const fragSpirV = lut::load_file_u32( cfg::kDebugFragShaderPath );

		VkShaderModuleCreateInfo code[2]{};
		code[0].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		code[0].codeSize = vertSpirV.size()*sizeof(std::uint32_t);
		code[0].pCode = vertSpirV.data();
	
		code[1].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		code[1].codeSize = fragSpirV.size()*sizeof(std::uint32_t);
		code[1].pCode = fragSpirV.data();


		// Define shader stages in the pipeline
		VkPipelineShaderStageCreateInfo stages[2]{};
		stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
		stages[0].pName = "main";
		stages[0].pNext = &code[0];

		stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		stages[1].pName = "main";
		stages[1].pNext = &code[1];


		// Depth stencil creation
		VkPipelineDepthStencilStateCreateInfo depthInfo{};
		depthInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		depthInfo.depthTestEnable = VK_TRUE;
		depthInfo.depthWriteEnable = VK_TRUE;
		depthInfo.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
		depthInfo.minDepthBounds = 0.f;
		depthInfo.maxDepthBounds = 1.f;


		VkPipelineVertexInputStateCreateInfo inputInfo{};
		inputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

		VkVertexInputBindingDescription vertexInputs[3]{};
		vertexInputs[0].binding = 0;
		vertexInputs[0].stride = sizeof(float)*3;
		vertexInputs[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

		vertexInputs[1].binding = 1;
		vertexInputs[1].stride = sizeof(float)*3;
		vertexInputs[1].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
		
		vertexInputs[2].binding = 2;
		vertexInputs[2].stride = sizeof(float)*2;
		vertexInputs[2].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;


		VkVertexInputAttributeDescription vertexAttributes[3]{};
		vertexAttributes[0].binding = 0; // must match binding above
		vertexAttributes[0].location = 0; // must match shader
		vertexAttributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
		vertexAttributes[0].offset = 0;
		
		vertexAttributes[1].binding = 1; // must match binding above
		vertexAttributes[1].location = 1; // must match shader
		vertexAttributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
		vertexAttributes[1].offset = 0;

		vertexAttributes[2].binding = 2; // must match binding above
		vertexAttributes[2].location = 2; // must match shader
		vertexAttributes[2].format = VK_FORMAT_R32G32_SFLOAT;
		vertexAttributes[2].offset = 0;


		inputInfo.vertexBindingDescriptionCount = 3; // number of vertexInputs above
		inputInfo.pVertexBindingDescriptions = vertexInputs;
		inputInfo.vertexAttributeDescriptionCount = 3; // number of vertexAttributes above
		inputInfo.pVertexAttributeDescriptions = vertexAttributes;


		// Define which primitive (point, line, triangle, ...) the input is assembled into for rasterization.
		VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};
		assemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		assemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		assemblyInfo.primitiveRestartEnable = VK_FALSE;

		// Define viewport and scissor regions
		VkViewport viewport{};
		viewport.x = 0.f;
		viewport.y = 0.f;
		viewport.width = float(aWindow.swapchainExtent.width);
		viewport.height = float(aWindow.swapchainExtent.height);
		viewport.minDepth = 0.f;
		viewport.maxDepth = 1.f;

		VkRect2D scissor{};
		scissor.offset = VkOffset2D{ 0, 0 };
		scissor.extent = VkExtent2D{ aWindow.swapchainExtent.width, aWindow.swapchainExtent.height };

		VkPipelineViewportStateCreateInfo viewportInfo{};
		viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportInfo.viewportCount = 1;
		viewportInfo.pViewports = &viewport;
		viewportInfo.scissorCount = 1;
		viewportInfo.pScissors = &scissor;

		// Define rasterization options
		VkPipelineRasterizationStateCreateInfo rasterInfo{};
		rasterInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterInfo.depthClampEnable = VK_FALSE;
		rasterInfo.rasterizerDiscardEnable = VK_FALSE;
		rasterInfo.polygonMode = VK_POLYGON_MODE_FILL;
		rasterInfo.cullMode = VK_CULL_MODE_BACK_BIT;
		rasterInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
		rasterInfo.depthBiasEnable = VK_FALSE;
		rasterInfo.lineWidth = 1.f; // required

		// Define multisampling state
		VkPipelineMultisampleStateCreateInfo samplingInfo{};
		samplingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		samplingInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

		// We define one blend state per color attachment - this example uses a single color attachment, so we only
		// need one. Right now, we don’t do any blending, so we can ignore most of the members.
		VkPipelineColorBlendAttachmentState blendStates[1]{};
		blendStates[0].blendEnable = VK_FALSE;
		blendStates[0].colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
		VkPipelineColorBlendStateCreateInfo blendInfo{};
		blendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		blendInfo.logicOpEnable = VK_FALSE;
		blendInfo.attachmentCount = 1;
		blendInfo.pAttachments = blendStates;

		// Pipeline rendering info
		// This is related to dynamic rendering (core in Vulkan 1.3)
		VkPipelineRenderingCreateInfo renderingInfo{};
		renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

		VkFormat const colorFormats[] = { VK_FORMAT_B8G8R8A8_SRGB };  // maybe?? changed from 16 SFLOAT
		renderingInfo.colorAttachmentCount = 1;
		renderingInfo.pColorAttachmentFormats = colorFormats;

		renderingInfo.depthAttachmentFormat = cfg::kDepthFormat;


		// Create pipeline
		VkGraphicsPipelineCreateInfo pipeInfo{};
		pipeInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		pipeInfo.pNext = &renderingInfo; // IMPORTANT! Don’t forget!

		pipeInfo.stageCount = 2; // vertex + fragment stages
		pipeInfo.pStages = stages;

		pipeInfo.pVertexInputState = &inputInfo;
		pipeInfo.pInputAssemblyState = &assemblyInfo;
		pipeInfo.pTessellationState = nullptr; // no tessellation
		pipeInfo.pViewportState = &viewportInfo;
		pipeInfo.pRasterizationState = &rasterInfo;
		pipeInfo.pMultisampleState = &samplingInfo;
		pipeInfo.pDepthStencilState = &depthInfo;
		pipeInfo.pColorBlendState = &blendInfo;
		pipeInfo.pDynamicState = nullptr; // no dynamic states

		pipeInfo.layout = aPipelineLayout;

		VkPipeline pipe = VK_NULL_HANDLE;
		if ( auto const res = vkCreateGraphicsPipelines( aWindow.device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &pipe ); VK_SUCCESS != res )
		{
			throw lut::Error( "Unable to create graphics pipeline\n"
			"vkCreateGraphicsPipelines() returned {}", lut::to_string(res)
			);
		}
    return lut::Pipeline( aWindow.device, pipe ); // changed from context to window
}




lut::Pipeline create_alpha_pipeline( lut::VulkanWindow const& aWindow, VkPipelineLayout aPipelineLayout )
{
    auto const vertSpirV = lut::load_file_u32( cfg::kVertShaderPath );
    auto const fragSpirV = lut::load_file_u32( cfg::kFAlphaFragShaderPath );

    VkShaderModuleCreateInfo code[2]{};
    code[0].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    code[0].codeSize = vertSpirV.size()*sizeof(std::uint32_t);
    code[0].pCode = vertSpirV.data();

    code[1].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    code[1].codeSize = fragSpirV.size()*sizeof(std::uint32_t);
    code[1].pCode = fragSpirV.data();


    // Define shader stages in the pipeline
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].pName = "main";
    stages[0].pNext = &code[0];

    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].pName = "main";
    stages[1].pNext = &code[1];


    // Depth stencil creation
    VkPipelineDepthStencilStateCreateInfo depthInfo{};
    depthInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthInfo.depthTestEnable = VK_TRUE;
    depthInfo.depthWriteEnable = VK_TRUE;
    depthInfo.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    depthInfo.minDepthBounds = 0.f;
    depthInfo.maxDepthBounds = 1.f;


    VkPipelineVertexInputStateCreateInfo inputInfo{};
    inputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    VkVertexInputBindingDescription vertexInputs[3]{};
    vertexInputs[0].binding = 0;
    vertexInputs[0].stride = sizeof(float)*3;
    vertexInputs[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	vertexInputs[1].binding = 1;
    vertexInputs[1].stride = sizeof(float)*3;
    vertexInputs[1].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    
    vertexInputs[2].binding = 2;
    vertexInputs[2].stride = sizeof(float)*2;
    vertexInputs[2].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;


    VkVertexInputAttributeDescription vertexAttributes[3]{};
    vertexAttributes[0].binding = 0; // must match binding above
    vertexAttributes[0].location = 0; // must match shader
    vertexAttributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    vertexAttributes[0].offset = 0;
    
    vertexAttributes[1].binding = 1; // must match binding above
    vertexAttributes[1].location = 1; // must match shader
    vertexAttributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    vertexAttributes[1].offset = 0;

	vertexAttributes[2].binding = 2; // must match binding above
    vertexAttributes[2].location = 2; // must match shader
    vertexAttributes[2].format = VK_FORMAT_R32G32_SFLOAT;
    vertexAttributes[2].offset = 0;


    inputInfo.vertexBindingDescriptionCount = 3; // number of vertexInputs above
    inputInfo.pVertexBindingDescriptions = vertexInputs;
    inputInfo.vertexAttributeDescriptionCount = 3; // number of vertexAttributes above
    inputInfo.pVertexAttributeDescriptions = vertexAttributes;



    // Define which primitive (point, line, triangle, ...) the input is assembled into for rasterization.
    VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};
    assemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    assemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    assemblyInfo.primitiveRestartEnable = VK_FALSE;

    // Define viewport and scissor regions
    VkViewport viewport{};
    viewport.x = 0.f;
    viewport.y = 0.f;
    viewport.width = float(aWindow.swapchainExtent.width);
    viewport.height = float(aWindow.swapchainExtent.height);
    viewport.minDepth = 0.f;
    viewport.maxDepth = 1.f;

    VkRect2D scissor{};
    scissor.offset = VkOffset2D{ 0, 0 };
    scissor.extent = VkExtent2D{ aWindow.swapchainExtent.width, aWindow.swapchainExtent.height };

    VkPipelineViewportStateCreateInfo viewportInfo{};
    viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportInfo.viewportCount = 1;
    viewportInfo.pViewports = &viewport;
    viewportInfo.scissorCount = 1;
    viewportInfo.pScissors = &scissor;

    // Define rasterization options
    VkPipelineRasterizationStateCreateInfo rasterInfo{};
    rasterInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterInfo.depthClampEnable = VK_FALSE;
    rasterInfo.rasterizerDiscardEnable = VK_FALSE;
    rasterInfo.polygonMode = VK_POLYGON_MODE_FILL;
    rasterInfo.cullMode = VK_CULL_MODE_NONE; // changed
    rasterInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterInfo.depthBiasEnable = VK_FALSE;
    rasterInfo.lineWidth = 1.f; // required

    // Define multisampling state
    VkPipelineMultisampleStateCreateInfo samplingInfo{};
    samplingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    samplingInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // We define one blend state per color attachment - this example uses a single color attachment, so we only
    // need one. Right now, we don’t do any blending, so we can ignore most of the members.
	VkPipelineColorBlendAttachmentState blendStates[3]{}; // added for G buffer
	for (int i = 0; i < 3; ++i)
	{
		blendStates[i].blendEnable = VK_FALSE;
		blendStates[i].colorBlendOp = VK_BLEND_OP_ADD;
		blendStates[i].srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
		blendStates[i].dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		blendStates[i].colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	}
	VkPipelineColorBlendStateCreateInfo blendInfo{};
	blendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blendInfo.logicOpEnable = VK_FALSE;
	blendInfo.attachmentCount = 3; // 3 now
	blendInfo.pAttachments = blendStates;

	// Pipeline rendering info
	// This is related to dynamic rendering (core in Vulkan 1.3)
	VkPipelineRenderingCreateInfo renderingInfo{};
	renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

	VkFormat const colorFormats[3] = { VK_FORMAT_R16G16B16A16_SFLOAT, VK_FORMAT_R16G16_SNORM, VK_FORMAT_R8G8_UNORM };  // maybe??
	renderingInfo.colorAttachmentCount = 3; // changing this for G buffer
	renderingInfo.pColorAttachmentFormats = colorFormats;

	renderingInfo.depthAttachmentFormat = cfg::kDepthFormat;


    // Create pipeline
    VkGraphicsPipelineCreateInfo pipeInfo{};
    pipeInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeInfo.pNext = &renderingInfo; // IMPORTANT! Don’t forget!

    pipeInfo.stageCount = 2; // vertex + fragment stages
    pipeInfo.pStages = stages;

    pipeInfo.pVertexInputState = &inputInfo;
    pipeInfo.pInputAssemblyState = &assemblyInfo;
    pipeInfo.pTessellationState = nullptr; // no tessellation
    pipeInfo.pViewportState = &viewportInfo;
    pipeInfo.pRasterizationState = &rasterInfo;
    pipeInfo.pMultisampleState = &samplingInfo;
    pipeInfo.pDepthStencilState = &depthInfo;
    pipeInfo.pColorBlendState = &blendInfo;
    pipeInfo.pDynamicState = nullptr; // no dynamic states

    pipeInfo.layout = aPipelineLayout;

    VkPipeline pipe = VK_NULL_HANDLE;
    if ( auto const res = vkCreateGraphicsPipelines( aWindow.device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &pipe ); VK_SUCCESS != res )
    {
        throw lut::Error( "Unable to create graphics pipeline\n"
        "vkCreateGraphicsPipelines() returned {}", lut::to_string(res)
        );
    }
    return lut::Pipeline( aWindow.device, pipe ); // changed from context to window
}


lut::Pipeline create_post_processing_pipeline( lut::VulkanWindow const& aWindow,
     VkPipelineLayout aPipelineLayout )
{
    // Load shader code
		// For this example, we only use the vertex and fragment shaders. Other shader stages (geometry, tessellation)
		// aren’t needed here, and as such we omit them.
		//
		// This uses a Vulkan 1.4 feature (from VK KHR maintenance5), which allows us to skip the VkShaderModule
		// creation and instead directly pass SPIR-V code to the pipeline creation.
		auto const vertSpirV = lut::load_file_u32( cfg::kFullscreenVertShaderPath );
		auto const fragSpirV = lut::load_file_u32( cfg::kFullscreenFragShaderPath );

		VkShaderModuleCreateInfo code[2]{};
		code[0].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		code[0].codeSize = vertSpirV.size()*sizeof(std::uint32_t);
		code[0].pCode = vertSpirV.data();
	
		code[1].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		code[1].codeSize = fragSpirV.size()*sizeof(std::uint32_t);
		code[1].pCode = fragSpirV.data();


		// Define shader stages in the pipeline
		VkPipelineShaderStageCreateInfo stages[2]{};
		stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
		stages[0].pName = "main";
		stages[0].pNext = &code[0];

		stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		stages[1].pName = "main";
		stages[1].pNext = &code[1];


		// Depth stencil creation
		VkPipelineDepthStencilStateCreateInfo depthInfo{};
		depthInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		depthInfo.depthTestEnable = VK_FALSE;
		depthInfo.depthWriteEnable = VK_FALSE;
		depthInfo.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
		depthInfo.minDepthBounds = 0.f;
		depthInfo.maxDepthBounds = 1.f;


		VkPipelineVertexInputStateCreateInfo inputInfo{};
		inputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

		inputInfo.vertexBindingDescriptionCount = 0; // number of vertexInputs above
		inputInfo.vertexAttributeDescriptionCount = 0; // number of vertexAttributes above


		// Define which primitive (point, line, triangle, ...) the input is assembled into for rasterization.
		VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};
		assemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		assemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		assemblyInfo.primitiveRestartEnable = VK_FALSE;

		// Define viewport and scissor regions
		VkViewport viewport{};
		viewport.x = 0.f;
		viewport.y = 0.f;
		viewport.width = float(aWindow.swapchainExtent.width);
		viewport.height = float(aWindow.swapchainExtent.height);
		viewport.minDepth = 0.f;
		viewport.maxDepth = 1.f;

		VkRect2D scissor{};
		scissor.offset = VkOffset2D{ 0, 0 };
		scissor.extent = VkExtent2D{ aWindow.swapchainExtent.width, aWindow.swapchainExtent.height };

		VkPipelineViewportStateCreateInfo viewportInfo{};
		viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		viewportInfo.viewportCount = 1;
		viewportInfo.pViewports = &viewport;
		viewportInfo.scissorCount = 1;
		viewportInfo.pScissors = &scissor;

		// Define rasterization options
		VkPipelineRasterizationStateCreateInfo rasterInfo{};
		rasterInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		rasterInfo.depthClampEnable = VK_FALSE;
		rasterInfo.rasterizerDiscardEnable = VK_FALSE;
		rasterInfo.polygonMode = VK_POLYGON_MODE_FILL;
		rasterInfo.cullMode = VK_CULL_MODE_NONE;
		rasterInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
		rasterInfo.depthBiasEnable = VK_FALSE;
		rasterInfo.lineWidth = 1.f; // required

		// Define multisampling state
		VkPipelineMultisampleStateCreateInfo samplingInfo{};
		samplingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		samplingInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

		// We define one blend state per color attachment - this example uses a single color attachment, so we only
		// need one. Right now, we don’t do any blending, so we can ignore most of the members.
		VkPipelineColorBlendAttachmentState blendStates[1]{};
		blendStates[0].blendEnable = VK_FALSE;
		blendStates[0].colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
		VkPipelineColorBlendStateCreateInfo blendInfo{};
		blendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		blendInfo.logicOpEnable = VK_FALSE;
		blendInfo.attachmentCount = 1;
		blendInfo.pAttachments = blendStates;

		// Pipeline rendering info
		// This is related to dynamic rendering (core in Vulkan 1.3)
		VkPipelineRenderingCreateInfo renderingInfo{};
		renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

		VkFormat const colorFormats[] = { aWindow.swapchainFormat };  // maybe??
		renderingInfo.colorAttachmentCount = 1;
		renderingInfo.pColorAttachmentFormats = colorFormats;

		renderingInfo.depthAttachmentFormat = VK_FORMAT_UNDEFINED;


		// Create pipeline
		VkGraphicsPipelineCreateInfo pipeInfo{};
		pipeInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
		pipeInfo.pNext = &renderingInfo; // IMPORTANT! Don’t forget!

		pipeInfo.stageCount = 2; // vertex + fragment stages
		pipeInfo.pStages = stages;

		pipeInfo.pVertexInputState = &inputInfo;
		pipeInfo.pInputAssemblyState = &assemblyInfo;
		pipeInfo.pTessellationState = nullptr; // no tessellation
		pipeInfo.pViewportState = &viewportInfo;
		pipeInfo.pRasterizationState = &rasterInfo;
		pipeInfo.pMultisampleState = &samplingInfo;
		pipeInfo.pDepthStencilState = &depthInfo;
		pipeInfo.pColorBlendState = &blendInfo;
		pipeInfo.pDynamicState = nullptr; // no dynamic states

		pipeInfo.layout = aPipelineLayout;

		VkPipeline pipe = VK_NULL_HANDLE;
		if ( auto const res = vkCreateGraphicsPipelines( aWindow.device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &pipe ); VK_SUCCESS != res )
		{
			throw lut::Error( "Unable to create graphics pipeline\n"
			"vkCreateGraphicsPipelines() returned {}", lut::to_string(res)
			);
		}
    return lut::Pipeline( aWindow.device, pipe ); // changed from context to window
}


lut::Pipeline create_overdraw_pipeline(lut::VulkanWindow const& aWindow,
	VkPipelineLayout aPipelineLayout)
{
	// Load shader code
		// For this example, we only use the vertex and fragment shaders. Other shader stages (geometry, tessellation)
		// aren’t needed here, and as such we omit them.
		//
		// This uses a Vulkan 1.4 feature (from VK KHR maintenance5), which allows us to skip the VkShaderModule
		// creation and instead directly pass SPIR-V code to the pipeline creation.
	auto const vertSpirV = lut::load_file_u32(cfg::kVertShaderPath);
	auto const fragSpirV = lut::load_file_u32(cfg::kCountingFragShaderPath);

	VkShaderModuleCreateInfo code[2]{};
	code[0].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	code[0].codeSize = vertSpirV.size() * sizeof(std::uint32_t);
	code[0].pCode = vertSpirV.data();

	code[1].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	code[1].codeSize = fragSpirV.size() * sizeof(std::uint32_t);
	code[1].pCode = fragSpirV.data();


	// Define shader stages in the pipeline
	VkPipelineShaderStageCreateInfo stages[2]{};
	stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	stages[0].pName = "main";
	stages[0].pNext = &code[0];

	stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	stages[1].pName = "main";
	stages[1].pNext = &code[1];


	// Depth stencil creation
	VkPipelineDepthStencilStateCreateInfo depthInfo{};
	depthInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthInfo.depthTestEnable = VK_FALSE;  // depth test disabled for overdraw visualization
	depthInfo.depthWriteEnable = VK_FALSE;
	depthInfo.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
	depthInfo.minDepthBounds = 0.f;
	depthInfo.maxDepthBounds = 1.f;


	VkPipelineVertexInputStateCreateInfo inputInfo{};
	inputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

	VkVertexInputBindingDescription vertexInputs[3]{};
	vertexInputs[0].binding = 0;
	vertexInputs[0].stride = sizeof(float) * 3;
	vertexInputs[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	vertexInputs[1].binding = 1;
	vertexInputs[1].stride = sizeof(float) * 3;
	vertexInputs[1].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	vertexInputs[2].binding = 2;
	vertexInputs[2].stride = sizeof(float) * 2;
	vertexInputs[2].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;


	VkVertexInputAttributeDescription vertexAttributes[3]{};
	vertexAttributes[0].binding = 0; // must match binding above
	vertexAttributes[0].location = 0; // must match shader
	vertexAttributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
	vertexAttributes[0].offset = 0;

	vertexAttributes[1].binding = 1; // must match binding above
	vertexAttributes[1].location = 1; // must match shader
	vertexAttributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
	vertexAttributes[1].offset = 0;

	vertexAttributes[2].binding = 2; // must match binding above
	vertexAttributes[2].location = 2; // must match shader
	vertexAttributes[2].format = VK_FORMAT_R32G32_SFLOAT;
	vertexAttributes[2].offset = 0;


	inputInfo.vertexBindingDescriptionCount = 3; // number of vertexInputs above
	inputInfo.pVertexBindingDescriptions = vertexInputs;
	inputInfo.vertexAttributeDescriptionCount = 3; // number of vertexAttributes above
	inputInfo.pVertexAttributeDescriptions = vertexAttributes;


	// Define which primitive (point, line, triangle, ...) the input is assembled into for rasterization.
	VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};
	assemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	assemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	assemblyInfo.primitiveRestartEnable = VK_FALSE;

	// Define viewport and scissor regions
	VkViewport viewport{};
	viewport.x = 0.f;
	viewport.y = 0.f;
	viewport.width = float(aWindow.swapchainExtent.width);
	viewport.height = float(aWindow.swapchainExtent.height);
	viewport.minDepth = 0.f;
	viewport.maxDepth = 1.f;

	VkRect2D scissor{};
	scissor.offset = VkOffset2D{ 0, 0 };
	scissor.extent = VkExtent2D{ aWindow.swapchainExtent.width, aWindow.swapchainExtent.height };

	VkPipelineViewportStateCreateInfo viewportInfo{};
	viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportInfo.viewportCount = 1;
	viewportInfo.pViewports = &viewport;
	viewportInfo.scissorCount = 1;
	viewportInfo.pScissors = &scissor;

	// Define rasterization options
	VkPipelineRasterizationStateCreateInfo rasterInfo{};
	rasterInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterInfo.depthClampEnable = VK_FALSE;
	rasterInfo.rasterizerDiscardEnable = VK_FALSE;
	rasterInfo.polygonMode = VK_POLYGON_MODE_FILL;
	rasterInfo.cullMode = VK_CULL_MODE_NONE;
	rasterInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	rasterInfo.depthBiasEnable = VK_FALSE;
	rasterInfo.lineWidth = 1.f; // required

	// Define multisampling state
	VkPipelineMultisampleStateCreateInfo samplingInfo{};
	samplingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	samplingInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	// We define one blend state per color attachment - this example uses a single color attachment, so we only
	// need one. Right now, we don’t do any blending, so we can ignore most of the members.
	VkPipelineColorBlendAttachmentState blendStates[1]{};
	blendStates[0].blendEnable = VK_TRUE;
	blendStates[0].srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
	blendStates[0].dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
	blendStates[0].colorBlendOp = VK_BLEND_OP_ADD;
	blendStates[0].srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	blendStates[0].dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	blendStates[0].alphaBlendOp = VK_BLEND_OP_ADD;
	blendStates[0].colorWriteMask = VK_COLOR_COMPONENT_R_BIT;
	VkPipelineColorBlendStateCreateInfo blendInfo{};
	blendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blendInfo.logicOpEnable = VK_FALSE;
	blendInfo.attachmentCount = 1;
	blendInfo.pAttachments = blendStates;

	// Pipeline rendering info
	// This is related to dynamic rendering (core in Vulkan 1.3)
	VkPipelineRenderingCreateInfo renderingInfo{};
	renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

	VkFormat const colorFormats[] = { VK_FORMAT_R32_SFLOAT };  // maybe??
	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachmentFormats = colorFormats;

	renderingInfo.depthAttachmentFormat = cfg::kDepthFormat;


	// Create pipeline
	VkGraphicsPipelineCreateInfo pipeInfo{};
	pipeInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipeInfo.pNext = &renderingInfo; // IMPORTANT! Don’t forget!

	pipeInfo.stageCount = 2; // vertex + fragment stages
	pipeInfo.pStages = stages;

	pipeInfo.pVertexInputState = &inputInfo;
	pipeInfo.pInputAssemblyState = &assemblyInfo;
	pipeInfo.pTessellationState = nullptr; // no tessellation
	pipeInfo.pViewportState = &viewportInfo;
	pipeInfo.pRasterizationState = &rasterInfo;
	pipeInfo.pMultisampleState = &samplingInfo;
	pipeInfo.pDepthStencilState = &depthInfo;
	pipeInfo.pColorBlendState = &blendInfo;
	pipeInfo.pDynamicState = nullptr; // no dynamic states

	pipeInfo.layout = aPipelineLayout;

	VkPipeline pipe = VK_NULL_HANDLE;
	if (auto const res = vkCreateGraphicsPipelines(aWindow.device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &pipe); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to create graphics pipeline\n"
			"vkCreateGraphicsPipelines() returned {}", lut::to_string(res)
		);
	}
	return lut::Pipeline(aWindow.device, pipe); // changed from context to window
}



lut::Pipeline create_overshading_pipeline(lut::VulkanWindow const& aWindow,
	VkPipelineLayout aPipelineLayout)
{
	auto const vertSpirV = lut::load_file_u32(cfg::kVertShaderPath);
	auto const fragSpirV = lut::load_file_u32(cfg::kCountingFragShaderPath);

	VkShaderModuleCreateInfo code[2]{};
	code[0].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	code[0].codeSize = vertSpirV.size() * sizeof(std::uint32_t);
	code[0].pCode = vertSpirV.data();

	code[1].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	code[1].codeSize = fragSpirV.size() * sizeof(std::uint32_t);
	code[1].pCode = fragSpirV.data();


	// Define shader stages in the pipeline
	VkPipelineShaderStageCreateInfo stages[2]{};
	stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	stages[0].pName = "main";
	stages[0].pNext = &code[0];

	stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	stages[1].pName = "main";
	stages[1].pNext = &code[1];


	// Depth stencil creation
	VkPipelineDepthStencilStateCreateInfo depthInfo{};
	depthInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthInfo.depthTestEnable = VK_TRUE;
	depthInfo.depthWriteEnable = VK_TRUE;
	depthInfo.depthCompareOp = VK_COMPARE_OP_LESS;
	depthInfo.minDepthBounds = 0.f;
	depthInfo.maxDepthBounds = 1.f;


	VkPipelineVertexInputStateCreateInfo inputInfo{};
	inputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

	VkVertexInputBindingDescription vertexInputs[3]{};
	vertexInputs[0].binding = 0;
	vertexInputs[0].stride = sizeof(float) * 3;
	vertexInputs[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	vertexInputs[1].binding = 1;
	vertexInputs[1].stride = sizeof(float) * 3;
	vertexInputs[1].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

	vertexInputs[2].binding = 2;
	vertexInputs[2].stride = sizeof(float) * 2;
	vertexInputs[2].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;


	VkVertexInputAttributeDescription vertexAttributes[3]{};
	vertexAttributes[0].binding = 0; // must match binding above
	vertexAttributes[0].location = 0; // must match shader
	vertexAttributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
	vertexAttributes[0].offset = 0;

	vertexAttributes[1].binding = 1; // must match binding above
	vertexAttributes[1].location = 1; // must match shader
	vertexAttributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
	vertexAttributes[1].offset = 0;

	vertexAttributes[2].binding = 2; // must match binding above
	vertexAttributes[2].location = 2; // must match shader
	vertexAttributes[2].format = VK_FORMAT_R32G32_SFLOAT;
	vertexAttributes[2].offset = 0;


	inputInfo.vertexBindingDescriptionCount = 3; // number of vertexInputs above
	inputInfo.pVertexBindingDescriptions = vertexInputs;
	inputInfo.vertexAttributeDescriptionCount = 3; // number of vertexAttributes above
	inputInfo.pVertexAttributeDescriptions = vertexAttributes;


	// Define which primitive (point, line, triangle, ...) the input is assembled into for rasterization.
	VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};
	assemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	assemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	assemblyInfo.primitiveRestartEnable = VK_FALSE;

	// Define viewport and scissor regions
	VkViewport viewport{};
	viewport.x = 0.f;
	viewport.y = 0.f;
	viewport.width = float(aWindow.swapchainExtent.width);
	viewport.height = float(aWindow.swapchainExtent.height);
	viewport.minDepth = 0.f;
	viewport.maxDepth = 1.f;

	VkRect2D scissor{};
	scissor.offset = VkOffset2D{ 0, 0 };
	scissor.extent = VkExtent2D{ aWindow.swapchainExtent.width, aWindow.swapchainExtent.height };

	VkPipelineViewportStateCreateInfo viewportInfo{};
	viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportInfo.viewportCount = 1;
	viewportInfo.pViewports = &viewport;
	viewportInfo.scissorCount = 1;
	viewportInfo.pScissors = &scissor;

	// Define rasterization options
	VkPipelineRasterizationStateCreateInfo rasterInfo{};
	rasterInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterInfo.depthClampEnable = VK_FALSE;
	rasterInfo.rasterizerDiscardEnable = VK_FALSE;
	rasterInfo.polygonMode = VK_POLYGON_MODE_FILL;
	rasterInfo.cullMode = VK_CULL_MODE_NONE;
	rasterInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	rasterInfo.depthBiasEnable = VK_FALSE;
	rasterInfo.lineWidth = 1.f; // required

	// Define multisampling state
	VkPipelineMultisampleStateCreateInfo samplingInfo{};
	samplingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	samplingInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	// We define one blend state per color attachment - this example uses a single color attachment, so we only
	// need one. Right now, we don’t do any blending, so we can ignore most of the members.
	VkPipelineColorBlendAttachmentState blendStates[1]{};
	blendStates[0].blendEnable = VK_TRUE;
	blendStates[0].srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
	blendStates[0].dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
	blendStates[0].colorBlendOp = VK_BLEND_OP_ADD;
	blendStates[0].srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	blendStates[0].dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	blendStates[0].alphaBlendOp = VK_BLEND_OP_ADD;
	blendStates[0].colorWriteMask = VK_COLOR_COMPONENT_R_BIT;
	VkPipelineColorBlendStateCreateInfo blendInfo{};
	blendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blendInfo.logicOpEnable = VK_FALSE;
	blendInfo.attachmentCount = 1;
	blendInfo.pAttachments = blendStates;

	// Pipeline rendering info
	// This is related to dynamic rendering (core in Vulkan 1.3)
	VkPipelineRenderingCreateInfo renderingInfo{};
	renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

	VkFormat const colorFormats[] = { VK_FORMAT_R32_SFLOAT };  // maybe??
	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachmentFormats = colorFormats;

	renderingInfo.depthAttachmentFormat = cfg::kDepthFormat;


	// Create pipeline
	VkGraphicsPipelineCreateInfo pipeInfo{};
	pipeInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipeInfo.pNext = &renderingInfo; // IMPORTANT! Don’t forget!

	pipeInfo.stageCount = 2; // vertex + fragment stages
	pipeInfo.pStages = stages;

	pipeInfo.pVertexInputState = &inputInfo;
	pipeInfo.pInputAssemblyState = &assemblyInfo;
	pipeInfo.pTessellationState = nullptr; // no tessellation
	pipeInfo.pViewportState = &viewportInfo;
	pipeInfo.pRasterizationState = &rasterInfo;
	pipeInfo.pMultisampleState = &samplingInfo;
	pipeInfo.pDepthStencilState = &depthInfo;
	pipeInfo.pColorBlendState = &blendInfo;
	pipeInfo.pDynamicState = nullptr; // no dynamic states

	pipeInfo.layout = aPipelineLayout;

	VkPipeline pipe = VK_NULL_HANDLE;
	if (auto const res = vkCreateGraphicsPipelines(aWindow.device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &pipe); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to create graphics pipeline\n"
			"vkCreateGraphicsPipelines() returned {}", lut::to_string(res)
		);
	}
	return lut::Pipeline(aWindow.device, pipe); // changed from context to window
}




lut::Pipeline create_visualisation_pipeline(lut::VulkanWindow const& aWindow,
	VkPipelineLayout aPipelineLayout)
{
	// Load shader code
		// For this example, we only use the vertex and fragment shaders. Other shader stages (geometry, tessellation)
		// aren’t needed here, and as such we omit them.
		//
		// This uses a Vulkan 1.4 feature (from VK KHR maintenance5), which allows us to skip the VkShaderModule
		// creation and instead directly pass SPIR-V code to the pipeline creation.
	auto const vertSpirV = lut::load_file_u32(cfg::kFullscreenVertShaderPath);
	auto const fragSpirV = lut::load_file_u32(cfg::kOverdrawFragShaderPath);

	VkShaderModuleCreateInfo code[2]{};
	code[0].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	code[0].codeSize = vertSpirV.size() * sizeof(std::uint32_t);
	code[0].pCode = vertSpirV.data();

	code[1].sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	code[1].codeSize = fragSpirV.size() * sizeof(std::uint32_t);
	code[1].pCode = fragSpirV.data();


	// Define shader stages in the pipeline
	VkPipelineShaderStageCreateInfo stages[2]{};
	stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	stages[0].pName = "main";
	stages[0].pNext = &code[0];

	stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	stages[1].pName = "main";
	stages[1].pNext = &code[1];


	// Depth stencil creation
	VkPipelineDepthStencilStateCreateInfo depthInfo{};
	depthInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthInfo.depthTestEnable = VK_FALSE;
	depthInfo.depthWriteEnable = VK_FALSE;
	depthInfo.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
	depthInfo.minDepthBounds = 0.f;
	depthInfo.maxDepthBounds = 1.f;


	VkPipelineVertexInputStateCreateInfo inputInfo{};
	inputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

	inputInfo.vertexBindingDescriptionCount = 0; // number of vertexInputs above
	inputInfo.vertexAttributeDescriptionCount = 0; // number of vertexAttributes above


	// Define which primitive (point, line, triangle, ...) the input is assembled into for rasterization.
	VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};
	assemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	assemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	assemblyInfo.primitiveRestartEnable = VK_FALSE;

	// Define viewport and scissor regions
	VkViewport viewport{};
	viewport.x = 0.f;
	viewport.y = 0.f;
	viewport.width = float(aWindow.swapchainExtent.width);
	viewport.height = float(aWindow.swapchainExtent.height);
	viewport.minDepth = 0.f;
	viewport.maxDepth = 1.f;

	VkRect2D scissor{};
	scissor.offset = VkOffset2D{ 0, 0 };
	scissor.extent = VkExtent2D{ aWindow.swapchainExtent.width, aWindow.swapchainExtent.height };

	VkPipelineViewportStateCreateInfo viewportInfo{};
	viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportInfo.viewportCount = 1;
	viewportInfo.pViewports = &viewport;
	viewportInfo.scissorCount = 1;
	viewportInfo.pScissors = &scissor;

	// Define rasterization options
	VkPipelineRasterizationStateCreateInfo rasterInfo{};
	rasterInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterInfo.depthClampEnable = VK_FALSE;
	rasterInfo.rasterizerDiscardEnable = VK_FALSE;
	rasterInfo.polygonMode = VK_POLYGON_MODE_FILL;
	rasterInfo.cullMode = VK_CULL_MODE_NONE;
	rasterInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	rasterInfo.depthBiasEnable = VK_FALSE;
	rasterInfo.lineWidth = 1.f; // required

	// Define multisampling state
	VkPipelineMultisampleStateCreateInfo samplingInfo{};
	samplingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	samplingInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	// We define one blend state per color attachment - this example uses a single color attachment, so we only
	// need one. Right now, we don’t do any blending, so we can ignore most of the members.
	VkPipelineColorBlendAttachmentState blendStates[1]{};
	blendStates[0].blendEnable = VK_FALSE;
	blendStates[0].colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	VkPipelineColorBlendStateCreateInfo blendInfo{};
	blendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	blendInfo.logicOpEnable = VK_FALSE;
	blendInfo.attachmentCount = 1;
	blendInfo.pAttachments = blendStates;

	// Pipeline rendering info
	// This is related to dynamic rendering (core in Vulkan 1.3)
	VkPipelineRenderingCreateInfo renderingInfo{};
	renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

	VkFormat const colorFormats[] = { aWindow.swapchainFormat };  // maybe??
	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachmentFormats = colorFormats;

	renderingInfo.depthAttachmentFormat = VK_FORMAT_UNDEFINED;


	// Create pipeline
	VkGraphicsPipelineCreateInfo pipeInfo{};
	pipeInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipeInfo.pNext = &renderingInfo; // IMPORTANT! Don’t forget!

	pipeInfo.stageCount = 2; // vertex + fragment stages
	pipeInfo.pStages = stages;

	pipeInfo.pVertexInputState = &inputInfo;
	pipeInfo.pInputAssemblyState = &assemblyInfo;
	pipeInfo.pTessellationState = nullptr; // no tessellation
	pipeInfo.pViewportState = &viewportInfo;
	pipeInfo.pRasterizationState = &rasterInfo;
	pipeInfo.pMultisampleState = &samplingInfo;
	pipeInfo.pDepthStencilState = &depthInfo;
	pipeInfo.pColorBlendState = &blendInfo;
	pipeInfo.pDynamicState = nullptr; // no dynamic states

	pipeInfo.layout = aPipelineLayout;

	VkPipeline pipe = VK_NULL_HANDLE;
	if (auto const res = vkCreateGraphicsPipelines(aWindow.device, VK_NULL_HANDLE, 1, &pipeInfo, nullptr, &pipe); VK_SUCCESS != res)
	{
		throw lut::Error("Unable to create graphics pipeline\n"
			"vkCreateGraphicsPipelines() returned {}", lut::to_string(res)
		);
	}
	return lut::Pipeline(aWindow.device, pipe); // changed from context to window
}