#include "data_types.hpp"
#include "config.hpp"
#include <vector>


lut::PipelineLayout create_pipeline_layout( lut::VulkanContext const& aContext, VkDescriptorSetLayout aSceneLayout, VkDescriptorSetLayout aObjectLayout);

lut::PipelineLayout create_debug_pipeline_layout( lut::VulkanContext const& aContext, VkDescriptorSetLayout aSceneLayout, VkDescriptorSetLayout aObjectLayout);

lut::PipelineLayout create_post_processing_pipeline_layout(lut::VulkanContext const& aContext, VkDescriptorSetLayout aSceneLayout, VkDescriptorSetLayout aFullscreenLayout);

lut::PipelineLayout create_overdraw_pipeline_layout(lut::VulkanContext const& aContext, VkDescriptorSetLayout aFullscreenLayout);

lut::Pipeline create_pipeline( lut::VulkanWindow const& aWindow, VkPipelineLayout aPipelineLayout );

lut::Pipeline create_debug_pipeline( lut::VulkanWindow const& aWindow, VkPipelineLayout aPipelineLayout );

lut::Pipeline create_alpha_pipeline( lut::VulkanWindow const&, VkPipelineLayout);

lut::Pipeline create_post_processing_pipeline( lut::VulkanWindow const& aWindow, VkPipelineLayout aPipelineLayout );

lut::Pipeline create_overdraw_pipeline(lut::VulkanWindow const& aWindow, VkPipelineLayout aPipelineLayout);

lut::Pipeline create_overshading_pipeline(lut::VulkanWindow const& aWindow, VkPipelineLayout aPipelineLayout);

lut::Pipeline create_visualisation_pipeline(lut::VulkanWindow const& aWindow, VkPipelineLayout aPipelineLayout);