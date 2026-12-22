#include "render_texture.hpp"


lut::ImageWithView create_render_texture(lut::VulkanWindow const& aWindow,lut::Allocator const& aAllocator)
{
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
    imageInfo.extent.width = aWindow.swapchainExtent.width;

    imageInfo.extent.height = aWindow.swapchainExtent.height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    
    VmaAllocationCreateInfo allocInfo{};
    allocInfo.flags = 0;
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    
    VkImage image = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    
    if( auto const res = vmaCreateImage( aAllocator.allocator, &imageInfo, &allocInfo,
        &image, &allocation, nullptr ); VK_SUCCESS != res )
    {
        throw lut::Error( "Unable to allocate render texture image.\n"
        "vmaCreateImage() returned {}", lut::to_string(res)
        );
    }
    
    lut::ImageWithView renderTexture( aAllocator.allocator, image, allocation );
    
    // Create the image view
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = renderTexture.image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;
    viewInfo.components = VkComponentMapping{};
    viewInfo.subresourceRange = VkImageSubresourceRange{
        VK_IMAGE_ASPECT_COLOR_BIT, // changed from VK_FORMAT_R16G16B16A16_SFLOAT
        0, 1,
        0, 1
    };
    
    if( auto const res = vkCreateImageView( aWindow.device, &viewInfo, nullptr,
            &renderTexture.view ); VK_SUCCESS != res )
    {
        throw lut::Error( "Unable to create image view\n"
        "vkCreateImageView() returned {}", lut::to_string(res)
        );
    }
    
    return renderTexture;
}


lut::ImageWithView create_normal_texture(lut::VulkanWindow const& aWindow, lut::Allocator const& aAllocator)
{
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = VK_FORMAT_R16G16_SNORM;
    imageInfo.extent.width = aWindow.swapchainExtent.width;

    imageInfo.extent.height = aWindow.swapchainExtent.height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.flags = 0;
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;

    VkImage image = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;

    if (auto const res = vmaCreateImage(aAllocator.allocator, &imageInfo, &allocInfo,
        &image, &allocation, nullptr); VK_SUCCESS != res)
    {
        throw lut::Error("Unable to allocate render texture image.\n"
            "vmaCreateImage() returned {}", lut::to_string(res)
        );
    }

    lut::ImageWithView renderTexture(aAllocator.allocator, image, allocation);

    // Create the image view
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = renderTexture.image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R16G16_SNORM;
    viewInfo.components = VkComponentMapping{};
    viewInfo.subresourceRange = VkImageSubresourceRange{
        VK_IMAGE_ASPECT_COLOR_BIT, // changed from VK_FORMAT_R16G16B16A16_SFLOAT
        0, 1,
        0, 1
    };

    if (auto const res = vkCreateImageView(aWindow.device, &viewInfo, nullptr,
        &renderTexture.view); VK_SUCCESS != res)
    {
        throw lut::Error("Unable to create image view\n"
            "vkCreateImageView() returned {}", lut::to_string(res)
        );
    }

    return renderTexture;
}


lut::ImageWithView create_material_texture(lut::VulkanWindow const& aWindow, lut::Allocator const& aAllocator)
{
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = VK_FORMAT_R8G8_UNORM;
    imageInfo.extent.width = aWindow.swapchainExtent.width;

    imageInfo.extent.height = aWindow.swapchainExtent.height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.flags = 0;
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;

    VkImage image = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;

    if (auto const res = vmaCreateImage(aAllocator.allocator, &imageInfo, &allocInfo,
        &image, &allocation, nullptr); VK_SUCCESS != res)
    {
        throw lut::Error("Unable to allocate render texture image.\n"
            "vmaCreateImage() returned {}", lut::to_string(res)
        );
    }

    lut::ImageWithView renderTexture(aAllocator.allocator, image, allocation);

    // Create the image view
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = renderTexture.image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R8G8_UNORM;
    viewInfo.components = VkComponentMapping{};
    viewInfo.subresourceRange = VkImageSubresourceRange{
        VK_IMAGE_ASPECT_COLOR_BIT, // changed from VK_FORMAT_R16G16B16A16_SFLOAT
        0, 1,
        0, 1
    };

    if (auto const res = vkCreateImageView(aWindow.device, &viewInfo, nullptr,
        &renderTexture.view); VK_SUCCESS != res)
    {
        throw lut::Error("Unable to create image view\n"
            "vkCreateImageView() returned {}", lut::to_string(res)
        );
    }

    return renderTexture;
}


lut::ImageWithView create_counter_texture(lut::VulkanWindow const& aWindow, lut::Allocator const& aAllocator)
{
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = VK_FORMAT_R32_SFLOAT;
    imageInfo.extent.width = aWindow.swapchainExtent.width;

    imageInfo.extent.height = aWindow.swapchainExtent.height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.flags = 0;
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;

    VkImage image = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;

    if (auto const res = vmaCreateImage(aAllocator.allocator, &imageInfo, &allocInfo,
        &image, &allocation, nullptr); VK_SUCCESS != res)
    {
        throw lut::Error("Unable to allocate render texture image.\n"
            "vmaCreateImage() returned {}", lut::to_string(res)
        );
    }

    lut::ImageWithView renderTexture(aAllocator.allocator, image, allocation);

    // Create the image view
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = renderTexture.image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R32_SFLOAT;
    viewInfo.components = VkComponentMapping{};
    viewInfo.subresourceRange = VkImageSubresourceRange{
        VK_IMAGE_ASPECT_COLOR_BIT, // changed from VK_FORMAT_R16G16B16A16_SFLOAT
        0, 1,
        0, 1
    };

    if (auto const res = vkCreateImageView(aWindow.device, &viewInfo, nullptr,
        &renderTexture.view); VK_SUCCESS != res)
    {
        throw lut::Error("Unable to create image view\n"
            "vkCreateImageView() returned {}", lut::to_string(res)
        );
    }

    return renderTexture;
}