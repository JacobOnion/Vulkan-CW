#include "data_types.hpp"

lut::DescriptorSetLayout create_scene_descriptor_layout( lut::VulkanWindow const& aWindow);

lut::DescriptorSetLayout create_object_descriptor_layout( lut::VulkanWindow const& aWindow);

lut::DescriptorSetLayout create_model_descriptor_layout( lut::VulkanWindow const& aWindow );

lut::DescriptorSetLayout create_fullscreen_descriptor_layout( lut::VulkanWindow const& aWindow );

lut::DescriptorSetLayout create_overdraw_descriptor_layout(lut::VulkanWindow const& aWindow);
