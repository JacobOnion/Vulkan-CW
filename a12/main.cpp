#include <volk/volk.h>

#include <print>
#include <chrono>
#include <limits>
#include <vector>
#include <stdexcept>
#include <string>
#include <filesystem>
#include <iostream>

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#if !defined(GLM_FORCE_RADIANS)
#	define GLM_FORCE_RADIANS
#endif
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../labut2/angle.hpp"
using namespace labut2::literals;

#include "../labut2/load.hpp"
#include "../labut2/error.hpp"
#include "../labut2/synch.hpp"
#include "../labut2/vkimage.hpp"
#include "../labut2/commands.hpp"
#include "../labut2/textures.hpp"
#include "../labut2/vkbuffer.hpp"
#include "../labut2/vkobject.hpp"
#include "../labut2/to_string.hpp"
#include "../labut2/descriptors.hpp"
#include "../labut2/vulkan_window.hpp"
namespace lut = labut2;

#include "baked_model.hpp"

#include"data_types.hpp"
#include "config.hpp"
#include "commands.hpp"
#include "descriptors.hpp"
#include "pipeline.hpp"
#include "depth_buffer.hpp"
#include "render_texture.hpp"
#include "overdraw_texture.hpp"

#include "vertex_data.hpp"
/* 
TO DO:
roughness and metalness need to be in srgb?
*/


namespace
{
	// GLFW callbacks
	void glfw_callback_key_press( GLFWwindow*, int, int, int, int );
	void glfw_callback_button( GLFWwindow*, int, int, int );
	void glfw_callback_motion( GLFWwindow*, double, double );

	enum class EInputState
	{
		forward,
		backward,
		strafeLeft,
		strafeRight,
		levitate,
		sink,
		fast,
		slow,
		mousing,
		max
	};

		struct UserState
		{
			bool inputMap[std::size_t(EInputState::max)] = {};

			float mouseX = 0.f, mouseY = 0.f;
			float previousX = 0.f, previousY = 0.f;

			bool wasMousing = false;

			glm::mat4 camera2world = glm::identity<glm::mat4>();
		};

		void update_user_state( UserState&, float aElapsedTime );

		enum class DebugView : std::uint32_t { Off = 0, MipLevels, FragDepth, DerivDepth, Overdraw, OverShading };
			DebugView gDebugView = DebugView::Off;

		bool postProcessingEnabled = false;


	// Helpers:


	void present_results( 
		VkQueue, 
		VkSwapchainKHR, 
		std::uint32_t aImageIndex, 
		VkSemaphore,
		bool& aNeedToRecreateSwapchain
	);

	void update_scene_uniforms(
		SceneUniform&,
		UserState const&,
		std::uint32_t aFramebufferWidth,
		std::uint32_t aFramebufferHeight
	);
}

int main() try
{
	std::printf("cwd: %s\n", std::filesystem::current_path().string().c_str());
	// Create Vulkan Window
	auto window = lut::make_vulkan_window();

	// Configure user pointer
	UserState state{};

	glfwSetWindowUserPointer( window.window, &state );

	// Configure the GLFW window
	glfwSetKeyCallback( window.window, &glfw_callback_key_press );
	glfwSetMouseButtonCallback( window.window, &glfw_callback_button );
	glfwSetCursorPosCallback( window.window, &glfw_callback_motion );

	// Create VMA allocator
	lut::Allocator allocator = lut::create_allocator( window );

	// Initialize resources
	lut::DescriptorSetLayout sceneLayout = create_scene_descriptor_layout( window );
	lut::DescriptorSetLayout objectLayout = create_object_descriptor_layout(window);
	lut::DescriptorSetLayout fullscreenLayout = create_fullscreen_descriptor_layout(window);
	lut::DescriptorSetLayout overdrawLayout = create_overdraw_descriptor_layout(window);

	lut::DescriptorSetLayout modelLayout = create_model_descriptor_layout( window );


	lut::PipelineLayout pipeLayout = create_pipeline_layout( window, sceneLayout.handle, modelLayout.handle );
	lut::PipelineLayout debugPipeLayout = create_debug_pipeline_layout(window, sceneLayout.handle, modelLayout.handle);
	lut::PipelineLayout fullscreenPipeLayout = create_post_processing_pipeline_layout(window, sceneLayout.handle, fullscreenLayout.handle); // changed
	lut::PipelineLayout overdrawPipeLayout = create_overdraw_pipeline_layout(window, overdrawLayout.handle);
	lut::Pipeline pipe = create_pipeline( window, pipeLayout.handle );
	lut::Pipeline modelPipe = create_pipeline(window, pipeLayout.handle);
	lut::Pipeline debugPipe = create_debug_pipeline(window, debugPipeLayout.handle);
	lut::Pipeline overdrawPipe = create_overdraw_pipeline(window, pipeLayout.handle); // maybe needs a new layout
	lut::Pipeline overshadingPipe = create_overshading_pipeline(window, pipeLayout.handle);
	lut::Pipeline visualisationPipe = create_visualisation_pipeline(window, overdrawPipeLayout.handle);
	lut::Pipeline alphaPipe = create_alpha_pipeline (window, pipeLayout.handle);
	lut::Pipeline postPipe = create_post_processing_pipeline( window, fullscreenPipeLayout.handle);

	// Create intermediate render texture
	//lut::Image renderTex = lut::create_render_texture2d(allocator, window.swapchainExtent.width, window.swapchainExtent.height);
	lut::ImageWithView renderTexture = create_render_texture(window, allocator);
	lut::ImageWithView normalsTexture = create_normal_texture(window, allocator);
	lut::ImageWithView materialsTexture = create_material_texture(window, allocator);
	//lut::ImageWithView overdrawTexture = create_overdraw_texture(window, allocator);
	lut::ImageWithView counterTexture = create_counter_texture(window, allocator);

	// Create depth buffer
	lut::ImageWithView depthBuffer = create_depth_buffer( window, allocator );

	lut::CommandPool cpool = lut::create_command_pool( window, VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT );
	
	// Set up frame management and semaphores
	std::size_t frameIndex = 0;
	std::vector<VkCommandBuffer> cbuffers;
	std::vector<lut::Fence> frameDone;
	std::vector<lut::Semaphore> imageAvailable, renderFinished;
	
	for( std::size_t i = 0; i < window.swapImages.size(); ++i )
	{
		cbuffers.emplace_back( lut::alloc_command_buffer( window, cpool.handle ) );
		frameDone.emplace_back( lut::create_fence( window.device, VK_FENCE_CREATE_SIGNALED_BIT ) );
		imageAvailable.emplace_back( lut::create_semaphore( window.device ) );
		renderFinished.emplace_back( lut::create_semaphore( window.device ) );
	}

	// Load mesh data
	TexturedMesh planeMesh = create_plane_mesh( window, allocator);
	BakedModel templeModel = load_baked_model(cfg::kTempleModel);
	std::vector<TempleMesh> templeMeshes;
	for (int i = 0; i < templeModel.meshes.size(); i++)
		templeMeshes.push_back(create_temple_mesh(window, allocator, templeModel.meshes[i]));
	//TempleMesh templeMesh = create_temple_mesh(window, allocator, templeModel.meshes);

	// Create buffer for scene uniforms
	lut::Buffer sceneUBO = lut::create_buffer(
	allocator,
	sizeof(SceneUniform),
	VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
	0,
	VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE
	);

	// Create buffer for 

	// Create descriptor pool
	lut::DescriptorPool dpool = lut::create_descriptor_pool( window );

	// allocate descriptor set for uniform buffer
	VkDescriptorSet sceneDescriptors = lut::alloc_desc_set( window, dpool.handle, sceneLayout.handle );
	{
		VkWriteDescriptorSet desc[1]{};

		VkDescriptorBufferInfo sceneUboInfo{};
		sceneUboInfo.buffer = sceneUBO.buffer;
		sceneUboInfo.range = VK_WHOLE_SIZE;

		desc[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		desc[0].dstSet = sceneDescriptors;
		desc[0].dstBinding = 0;
		desc[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		desc[0].descriptorCount = 1;
		desc[0].pBufferInfo = &sceneUboInfo;
		
		
		constexpr auto numSets = sizeof(desc)/sizeof(desc[0]);
		vkUpdateDescriptorSets( window.device, numSets, desc, 0, nullptr );
	}
	
	// load textures into image
	std::vector<lut::Image> templeTextures;
	std::vector<lut::ImageView> templeTexViews;
	{
		lut::CommandPool loadCmdPool = lut::create_command_pool( window, 
			VK_COMMAND_POOL_CREATE_TRANSIENT_BIT );		

		for (int i = 0; i < templeModel.textures.size(); i++)
		{
			VkFormat format = templeModel.textures[i].space == ETextureSpace::srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
			lut::Image tex = lut::load_image_texture2d(templeModel.textures[i].path.c_str(), window, format, loadCmdPool.handle, allocator );

			assert(tex.image != VK_NULL_HANDLE);
			
			templeTextures.push_back(std::move(tex));
			templeTexViews.push_back(lut::create_image_view_texture2d(window, templeTextures.back().image, format));
		}
	}

	// create default texture sampler
	lut::Sampler defaultSampler = lut::create_default_sampler( window );

	// Create descriptor set for texture
	/*VkDescriptorSet floorDescriptors = lut::alloc_desc_set( window, dpool.handle, objectLayout.handle );
	{
		VkWriteDescriptorSet desc[1]{};
		
		VkDescriptorImageInfo textureInfo{};
		textureInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		textureInfo.imageView = floorView.handle;
		textureInfo.sampler = defaultSampler.handle;
		
		desc[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		desc[0].dstSet = floorDescriptors;
		desc[0].dstBinding = 0;
		desc[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		desc[0].descriptorCount = 1;
		desc[0].pImageInfo = &textureInfo;
		
		
		constexpr auto numSets = sizeof(desc)/sizeof(desc[0]);
		vkUpdateDescriptorSets( window.device, numSets, desc, 0, nullptr );
	}*/

	// Create vector of descriptor sets for each material in model
	std::vector<VkDescriptorSet> templeMatDescriptorSets;
	templeMatDescriptorSets.reserve(templeModel.materials.size());
	for (int i = 0; i < templeModel.materials.size(); ++i)
	{
		VkDescriptorSet MatDescriptor = lut::alloc_desc_set( window, dpool.handle, modelLayout.handle );
		{
			VkWriteDescriptorSet desc[3]{};
			
			VkDescriptorImageInfo textureInfo[3] {};
			textureInfo[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			textureInfo[0].imageView = templeTexViews[templeModel.materials[i].baseColorTextureId].handle;
			textureInfo[0].sampler = defaultSampler.handle;

			textureInfo[1].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			textureInfo[1].imageView = templeTexViews[templeModel.materials[i].roughnessTextureId].handle;
			textureInfo[1].sampler = defaultSampler.handle;

			textureInfo[2].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			textureInfo[2].imageView = templeTexViews[templeModel.materials[i].metalnessTextureId].handle;
			textureInfo[2].sampler = defaultSampler.handle;

			for (std::uint32_t binding = 0; binding < 3; ++binding)
			{
				desc[binding].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
				desc[binding].dstSet = MatDescriptor;
				desc[binding].dstBinding = binding;
				desc[binding].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
				desc[binding].descriptorCount = 1;
				desc[binding].pImageInfo = &textureInfo[binding];
			}
			
			vkUpdateDescriptorSets( window.device, 3, desc, 0, nullptr );
		}
		templeMatDescriptorSets.push_back(MatDescriptor);
	}


	ImageAndView depthTarget;
	depthTarget.image = depthBuffer.image;
	depthTarget.view = depthBuffer.view;

	ImageAndView preRenderColor;
	preRenderColor.image = renderTexture.image;
	preRenderColor.view = renderTexture.view;

	ImageAndView normalsTarget;
	normalsTarget.image = normalsTexture.image;
	normalsTarget.view = normalsTexture.view;

	ImageAndView materialsTarget;
	materialsTarget.image = materialsTexture.image;
	materialsTarget.view = materialsTexture.view;

	VkImageView colorViews[4] = { preRenderColor.view, normalsTarget.view,
		materialsTarget.view, depthTarget.view };
	
	// Descriptor set for fullscreen render pass
	VkDescriptorSet fullscreenDescriptors = lut::alloc_desc_set( window, dpool.handle, fullscreenLayout.handle ); // changed from objectLayout
	{
		VkDescriptorImageInfo fullscreenInfo[4]{};
		VkWriteDescriptorSet desc[4]{}; // added 3 attachments
		for (int i = 0; i < 4; ++i)
		{
			fullscreenInfo[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			fullscreenInfo[i].imageView = colorViews[i];
			fullscreenInfo[i].sampler = defaultSampler.handle;

			desc[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			desc[i].dstSet = fullscreenDescriptors;
			desc[i].dstBinding = i;
			desc[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			desc[i].descriptorCount = 1;
			desc[i].pImageInfo = &fullscreenInfo[i];
		}
		
		constexpr auto numSets = sizeof(desc)/sizeof(desc[0]);
		vkUpdateDescriptorSets( window.device, numSets, desc, 0, nullptr );
	}


	ImageAndView renderCount;
	renderCount.image = counterTexture.image;
	renderCount.view = counterTexture.view;


	VkDescriptorSet OverdrawDescriptors = lut::alloc_desc_set(window, dpool.handle, overdrawLayout.handle); // changed from objectLayout
	{
		VkDescriptorImageInfo fullscreenInfo[1]{};
		VkWriteDescriptorSet desc[1]{};

			fullscreenInfo[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			fullscreenInfo[0].imageView = renderCount.view;
			fullscreenInfo[0].sampler = defaultSampler.handle;

			desc[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			desc[0].dstSet = OverdrawDescriptors;
			desc[0].dstBinding = 0;
			desc[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			desc[0].descriptorCount = 1;
			desc[0].pImageInfo = &fullscreenInfo[0];
		

		constexpr auto numSets = sizeof(desc) / sizeof(desc[0]);
		vkUpdateDescriptorSets(window.device, numSets, desc, 0, nullptr);
	}



	//VkDeviceSize alignment = window.device.min
	//VkDeviceSize lightingOffset = (sizeof())
	
		// Application main loop
	bool recreateSwapchain = false;
	auto previousClock = Clock_::now();

	while( !glfwWindowShouldClose( window.window ) )
	{
		glfwPollEvents();

		// Recreate swapchain if needed
		if( recreateSwapchain )
		{
			vkDeviceWaitIdle(window.device);
			lut::recreate_swapchain(window);
			//REWRITE THIS
				renderTexture = create_render_texture( window, allocator );

				VkWriteDescriptorSet desc[4]{};
				for (int i = 0; i < 4; ++i)
				{
					VkDescriptorImageInfo fullscreenInfo{};
					fullscreenInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
					fullscreenInfo.imageView = renderTexture.view;
					fullscreenInfo.sampler = defaultSampler.handle;

					desc[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
					desc[i].dstSet = fullscreenDescriptors;
					desc[i].dstBinding = i;
					desc[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
					desc[i].descriptorCount = 1;
					desc[i].pImageInfo = &fullscreenInfo;
				}

				constexpr auto numSets = sizeof(desc) / sizeof(desc[0]);
				vkUpdateDescriptorSets(window.device, numSets, desc, 0, nullptr);

				// ADD OVERDRAW

			depthBuffer = create_depth_buffer( window, allocator );
			renderFinished.clear();
			
			for (std::size_t i = 0; i < window.swapImages.size(); i++)
				renderFinished.emplace_back(lut::create_semaphore(window.device));
			
			pipe = create_pipeline(window, pipeLayout.handle);
			debugPipe = create_debug_pipeline(window, debugPipeLayout.handle);
			alphaPipe = create_alpha_pipeline ( window, pipeLayout.handle ); 
			

			recreateSwapchain = false;
			continue;
		}

		// Wait for per-frame resources to be available
		frameIndex++;
		frameIndex %= cbuffers.size();

		assert ( frameIndex < frameDone.size() );

		if (auto const res = vkWaitForFences(window.device, 1,
			 &frameDone[frameIndex].handle, VK_TRUE, std::numeric_limits<std::uint64_t>::max()); VK_SUCCESS != res)
		{
			throw lut::Error( "Unable to wait for frame fence {}\n"
				"vkWaitForFences() returned {}", frameIndex, lut::to_string(res)
			);
		}

		// Acquire next swap chain image
		assert( frameIndex < imageAvailable.size() );
		
		std::uint32_t imageIndex = 0;
		auto const acquireRes = vkAcquireNextImageKHR(
			window.device,
			window.swapchain,
			std::numeric_limits<std::uint64_t>::max(),
			imageAvailable[frameIndex].handle,
			VK_NULL_HANDLE,
			&imageIndex
		);

		// Window has been resized
		if( VK_SUBOPTIMAL_KHR == acquireRes || VK_ERROR_OUT_OF_DATE_KHR == acquireRes )
		{
			recreateSwapchain = true;

			if( VK_ERROR_OUT_OF_DATE_KHR == acquireRes )
			{
			// Step back a frame to prevent waiting for barriers that will never return
			frameIndex = (frameIndex + cbuffers.size() -1) % cbuffers.size();
			continue;
			}
		}

		if ( VK_SUCCESS != acquireRes )
		{
			throw lut::Error( "Unable to acquire next swapchain image\n"
				"vkAcquireNextImageKHR() returned {}", lut::to_string(acquireRes)
			);
		}

		// Reset fence
		// Do this only after AcquireNextImage(), so that we can wait on the same fence again in case the swapchain
		// had to be re-created.
		if( auto const res = vkResetFences( window.device, 1, &frameDone[frameIndex].handle ); VK_SUCCESS != res )
		{
		 	throw lut::Error( "Unable to reset frame fence {}\n"
		 		"vkResetFences() returned {}", frameIndex, lut::to_string(res)
			);
		}


		// Update state
		auto const now = Clock_::now();
		auto const dt = std::chrono::duration_cast<Secondsf_>(now-previousClock).count();
		previousClock = now;

		uint32_t mode = uint32_t(gDebugView);
		uint32_t mosaic = postProcessingEnabled ? (uint32_t)1 : (uint32_t)0;

		
		RenderVariants variants = RenderVariants {
			mode,
			mosaic
		};
		
			// Select correct pipeline and layout depending on if debug views are enabled
		bool const debug = gDebugView != DebugView::Off;
		bool const overdraw = gDebugView == DebugView::Overdraw;
		bool const overshading = gDebugView == DebugView::OverShading;
		
		lut::PipelineLayout const& currentPipeLayout = (overdraw || overshading) ? pipeLayout : debug ? debugPipeLayout : pipeLayout;
		lut::Pipeline const& currentPipe = overshading ? overshadingPipe : overdraw ? overdrawPipe : debug ? debugPipe : pipe;
		lut::Pipeline const& currentAlphaPipe = overshading ? overshadingPipe : overdraw ? overdrawPipe : debug ? debugPipe : alphaPipe;


		//lut::PipelineLayout const& currentPipeLayout = pipeLayout;
		//lut::Pipeline const& currentPipe = pipe;
		//lut::Pipeline const& currentAlphaPipe = alphaPipe;


		update_user_state( state, dt );

		// prepare data for this frame
		SceneUniform sceneUniforms{};
		update_scene_uniforms( sceneUniforms, state, window.swapchainExtent.width, window.swapchainExtent.height);

		sceneUniforms.lightPos = cfg::lightPos;
		sceneUniforms.lightCol = cfg::lightCol;
		sceneUniforms.ambientBrightness = cfg::ambientBrightness;


		static_assert(offsetof(SceneUniform, camPos) == 192);
		static_assert(offsetof(SceneUniform, lightPos) == 204);
		static_assert(offsetof(SceneUniform, lightCol) == 216);

		// Moved imageandviews, might break resizing
		ImageAndView colorTarget;
		colorTarget.image = window.swapImages[imageIndex];
		colorTarget.view = window.swapViews[imageIndex];


		FrameTargets targets = FrameTargets{ colorTarget,
		 depthTarget,
		 preRenderColor,
		 normalsTarget,
		 materialsTarget,
		 renderCount,
		  window.swapchainExtent };
		

		SceneContext context = SceneContext {
			currentPipeLayout.handle,
			sceneUBO.buffer,
			sceneDescriptors,
			fullscreenDescriptors,
			fullscreenPipeLayout.handle,
			postPipe.handle,
			sceneUniforms
		};


		//if (gDebugView != DebugView::Off)
		//	context.pipelineLayout = debugPipeLayout.handle;

		std::vector<RenderItem> opaques;
		std::vector<RenderItem> transparents;


		for (int i = 0; i < templeMeshes.size(); i++)
		{
			if ( templeModel.materials[templeMeshes[i].materialId].alphaMaskTextureId != 0xffffffff)
			{
				transparents.push_back( RenderItem {
					currentAlphaPipe.handle,
					templeMeshes[i].indices.buffer,
					templeMeshes[i].positions.buffer,
					templeMeshes[i].normals.buffer,
					templeMeshes[i].texCoords.buffer,
					templeMeshes[i].vertexCount,
					templeMatDescriptorSets[templeMeshes[i].materialId]
				} );
			}
			else
			{
				opaques.push_back( RenderItem {
					currentPipe.handle,
					templeMeshes[i].indices.buffer,
					templeMeshes[i].positions.buffer,
					templeMeshes[i].normals.buffer,
					templeMeshes[i].texCoords.buffer,
					templeMeshes[i].vertexCount,
					templeMatDescriptorSets[templeMeshes[i].materialId]
				});
			}
		}
		//record and submit commands
		assert( std::size_t(imageIndex) < window.swapImages.size() );
		
		if (gDebugView == DebugView::Overdraw || gDebugView == DebugView::OverShading)
		{
			context.fullscreenPipe = visualisationPipe.handle;
			context.fullscreenPipelineLayout = overdrawPipeLayout.handle;
			context.fullscreenDescriptors = OverdrawDescriptors;
			record_overdraw_commands(cbuffers[frameIndex], targets, context, opaques, transparents, variants);
		}
		else if (gDebugView != DebugView::Off )
			record_debug_commands(cbuffers[frameIndex], targets, context, opaques, transparents, variants);
		else
			record_commands(cbuffers[frameIndex], targets, context, opaques, transparents, variants);
		
		assert(std::size_t(imageIndex) < renderFinished.size());

		submit_commands(window, cbuffers[frameIndex], frameDone[frameIndex].handle,
			 imageAvailable[frameIndex].handle, renderFinished[imageIndex].handle
			);

		present_results(window.presentQueue,
			 window.swapchain,
			  imageIndex,
			   renderFinished[imageIndex].handle,
			    recreateSwapchain);
				
	} // End of main application loop

	// Cleanup takes place automatically in the destructors, but we still need
	// to ensure that all Vulkan commands have finished before that.
	vkDeviceWaitIdle( window.device );

	return 0;
}

catch( std::exception const& eErr )
{
	std::print( stderr, "\n" );
	std::print( stderr, "Error: {}\n", eErr.what() );
	return 1;
}



namespace
{
	void glfw_callback_key_press( GLFWwindow* aWindow, int aKey, int /*aScanCode*/, int aAction, int /*aModifierFlags*/ )
	{
		if( GLFW_KEY_ESCAPE == aKey && GLFW_PRESS == aAction )
		{
			glfwSetWindowShouldClose( aWindow, GLFW_TRUE );
		}

		if( GLFW_KEY_1 == aKey && GLFW_PRESS == aAction )
		{
			gDebugView = DebugView::Off;
		}
		if( GLFW_KEY_2 == aKey && GLFW_PRESS == aAction )
		{
			gDebugView = DebugView::MipLevels;
		}
		if( GLFW_KEY_3 == aKey && GLFW_PRESS == aAction )
		{
			gDebugView = DebugView::FragDepth;
		}
		if( GLFW_KEY_4 == aKey && GLFW_PRESS == aAction )
		{
			gDebugView = DebugView::DerivDepth;
		}
		if (GLFW_KEY_5 == aKey && GLFW_PRESS == aAction)
		{
			gDebugView = DebugView::Overdraw;
		}
		if (GLFW_KEY_6 == aKey && GLFW_PRESS == aAction)
		{
			gDebugView = DebugView::OverShading;
		}

		if( GLFW_KEY_0 == aKey && GLFW_PRESS == aAction )
		{
			postProcessingEnabled = !postProcessingEnabled;
		}



		auto state = static_cast<UserState*>(glfwGetWindowUserPointer( aWindow ));
		assert( state );
		
		bool const isReleased = (GLFW_RELEASE == aAction);
		
		switch( aKey )
		{
			case GLFW_KEY_W:
				state->inputMap[std::size_t(EInputState::forward)] = !isReleased;
				break;
			case GLFW_KEY_S:
				state->inputMap[std::size_t(EInputState::backward)] = !isReleased;
				break;
			case GLFW_KEY_A:
				state->inputMap[std::size_t(EInputState::strafeLeft)] = !isReleased;
				break;
			case GLFW_KEY_D:
				state->inputMap[std::size_t(EInputState::strafeRight)] = !isReleased;
				break;
			case GLFW_KEY_E:
				state->inputMap[std::size_t(EInputState::levitate)] = !isReleased;
				break;
			case GLFW_KEY_Q:
				state->inputMap[std::size_t(EInputState::sink)] = !isReleased;
				break;

			case GLFW_KEY_LEFT_SHIFT: [[fallthrough]];
			case GLFW_KEY_RIGHT_SHIFT:
				state->inputMap[std::size_t(EInputState::fast)] = !isReleased;
				break;
			
			case GLFW_KEY_LEFT_CONTROL: [[fallthrough]];
			case GLFW_KEY_RIGHT_CONTROL:
				state->inputMap[std::size_t(EInputState::slow)] = !isReleased;
				break;

			default:
			;
		}
	}

	void glfw_callback_button( GLFWwindow* aWin, int aBut, int aAct, int )
	{
		auto state = static_cast<UserState*>(glfwGetWindowUserPointer( aWin ));
		assert( state );

		if( GLFW_MOUSE_BUTTON_RIGHT == aBut && GLFW_PRESS == aAct )
		{
			auto& flag = state->inputMap[std::size_t(EInputState::mousing)];

			flag = !flag;
			if( flag )
				glfwSetInputMode( aWin, GLFW_CURSOR, GLFW_CURSOR_DISABLED );
			else
				glfwSetInputMode( aWin, GLFW_CURSOR, GLFW_CURSOR_NORMAL );
		}
	}

	void glfw_callback_motion( GLFWwindow* aWin, double aX, double aY )
	{
		auto state = static_cast<UserState*>(glfwGetWindowUserPointer( aWin ));
		assert( state );

		state->mouseX = float(aX);
		state->mouseY = float(aY);
	}


	void update_user_state( UserState& aState, float aElapsedTime )
	{
		auto& cam = aState.camera2world;
		
		if( aState.inputMap[std::size_t(EInputState::mousing)] )
		{
			// Only update the rotation on the second frame of mouse navigation. This ensures that the previousX
			// and Y variables are initialized to sensible values.
			if( aState.wasMousing )
			{
				auto const sens = cfg::kCameraMouseSensitivity;
				auto const dx = sens * (aState.mouseX-aState.previousX);
				auto const dy = sens * (aState.mouseY-aState.previousY);	
				cam = cam * glm::rotate( -dy, glm::vec3( 1.f, 0.f, 0.f ) );
				cam = cam * glm::rotate( -dx, glm::vec3( 0.f, 1.f, 0.f ) );
			}

			aState.previousX = aState.mouseX;
			aState.previousY = aState.mouseY;
			aState.wasMousing = true;
		}
		else {
			aState.wasMousing = false;
		}

		auto const move = aElapsedTime * cfg::kCameraBaseSpeed *
			(aState.inputMap[std::size_t(EInputState::fast)] ? cfg::kCameraFastMult:1.f) *
			(aState.inputMap[std::size_t(EInputState::slow)] ? cfg::kCameraSlowMult:1.f);
		
		if( aState.inputMap[std::size_t(EInputState::forward)] )
			cam = cam * glm::translate( glm::vec3( 0.f, 0.f, -move ) );
		if( aState.inputMap[std::size_t(EInputState::backward)] )
			cam = cam * glm::translate( glm::vec3( 0.f, 0.f, +move ) );
		
		if( aState.inputMap[std::size_t(EInputState::strafeLeft)] )
			cam = cam * glm::translate( glm::vec3( -move, 0.f, 0.f ) );
		if( aState.inputMap[std::size_t(EInputState::strafeRight)] )
			cam = cam * glm::translate( glm::vec3( +move, 0.f, 0.f ) );
		
		if( aState.inputMap[std::size_t(EInputState::levitate)] )
			cam = cam * glm::translate( glm::vec3( 0.f, +move, 0.f ) );
		if( aState.inputMap[std::size_t(EInputState::sink)] )
			cam = cam * glm::translate( glm::vec3( 0.f, -move, 0.f ) );
	}
}



namespace 
{
	void update_scene_uniforms( SceneUniform& aSceneUniforms, UserState const& aUserState, std::uint32_t aFramebufferWidth, std::uint32_t aFramebufferHeight )
	{
		float const aspect = aFramebufferWidth / float(aFramebufferHeight);
		
		aSceneUniforms.projection = glm::perspectiveRH_ZO(
			lut::Radians( cfg::kCameraFov ).value(),
			aspect,
			cfg::kCameraNear,
			cfg::kCameraFar
		);
		aSceneUniforms.projection[1][1] *= -1.f; // mirror Y axis
		
		aSceneUniforms.camera = glm::inverse(aUserState.camera2world);
		
		aSceneUniforms.projCam = aSceneUniforms.projection * aSceneUniforms.camera;

		aSceneUniforms.camPos = glm::vec3(aUserState.camera2world[3]);
	}
}


namespace {
	void present_results( 
			VkQueue aPresentQueue, 
			VkSwapchainKHR aSwapchain, 
			std::uint32_t aImageIndex, 
			VkSemaphore aSemaphore,
			bool& aNeedToRecreateSwapchain
		)
	{
		VkPresentInfoKHR presentInfo{};
			presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
			presentInfo.waitSemaphoreCount = 1;
			presentInfo.pWaitSemaphores = &aSemaphore;
			presentInfo.swapchainCount = 1;
			presentInfo.pSwapchains = &aSwapchain;
			presentInfo.pImageIndices = &aImageIndex;
			presentInfo.pResults = nullptr;

			auto const presentRes = vkQueuePresentKHR(aPresentQueue, &presentInfo);

			if( VK_SUBOPTIMAL_KHR == presentRes || VK_ERROR_OUT_OF_DATE_KHR == presentRes )
			{
				aNeedToRecreateSwapchain = true;
			}
			else if( VK_SUCCESS != presentRes )
			{
				throw lut::Error( "Unable to present swapchain image {}\n"
					"vkQueuePresentKHR() returned {}", aImageIndex, lut::to_string(presentRes)
				);
			}
	}
}
//EOF vim:syntax=cpp:foldmethod=marker:ts=4:noexpandtab:
