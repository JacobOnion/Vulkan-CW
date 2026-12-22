#include "data_types.hpp"
#include "config.hpp"

lut::ImageWithView create_render_texture(lut::VulkanWindow const& aWindow,lut::Allocator const& aAllocator);

lut::ImageWithView create_normal_texture(lut::VulkanWindow const& aWindow, lut::Allocator const& aAllocator);

lut::ImageWithView create_material_texture(lut::VulkanWindow const& aWindow, lut::Allocator const& aAllocator);

lut::ImageWithView create_counter_texture(lut::VulkanWindow const& aWindow, lut::Allocator const& aAllocator);