#include "descriptors.hpp"


lut::DescriptorSetLayout create_scene_descriptor_layout( lut::VulkanWindow const& aWindow )
{
    VkDescriptorSetLayoutBinding bindings[1]{};
    bindings[0].binding = 0; // number must match the index of the corresponding
        // binding = N declaration in the shader(s)!
    bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = sizeof(bindings)/sizeof(bindings[0]);
    layoutInfo.pBindings = bindings;
    
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    if( auto const res = vkCreateDescriptorSetLayout( aWindow.device, &layoutInfo,
    nullptr, &layout ); VK_SUCCESS != res )
    {
        throw lut::Error( "Unable to create descriptor set layout\n"
            "vkCreateDescriptorSetLayout() returned {}", lut::to_string(res)
        );
    }
    
    return lut::DescriptorSetLayout( aWindow.device, layout );
}


lut::DescriptorSetLayout create_object_descriptor_layout( lut::VulkanWindow const& aWindow )
{
    VkDescriptorSetLayoutBinding bindings[1]{};
    bindings[0].binding = 0; // this must match the shaders
    bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = sizeof(bindings)/sizeof(bindings[0]);
    layoutInfo.pBindings = bindings;

    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    if ( auto const res = vkCreateDescriptorSetLayout( aWindow.device, &layoutInfo, 
        nullptr, &layout ); VK_SUCCESS != res )
    {
        throw lut::Error( "Unable to create descriptor set layout\n"
        "vkCreateDescriptorSetLayout() returned {}", lut::to_string(res)
        );
    }
    
    return lut::DescriptorSetLayout( aWindow.device, layout );
}


lut::DescriptorSetLayout create_model_descriptor_layout( lut::VulkanWindow const& aWindow )
{
    VkDescriptorSetLayoutBinding bindings[3]{};

    for (int i = 0; i < 3; ++i)
    {
        bindings[i].binding = i; // this must match the shaders
        bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindings[i].descriptorCount = 1;
        bindings[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    }
    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = sizeof(bindings)/sizeof(bindings[0]);
    layoutInfo.pBindings = bindings;

    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    if ( auto const res = vkCreateDescriptorSetLayout( aWindow.device, &layoutInfo, 
        nullptr, &layout ); VK_SUCCESS != res )
    {
        throw lut::Error( "Unable to create descriptor set layout\n"
        "vkCreateDescriptorSetLayout() returned {}", lut::to_string(res)
        );
    }
    
    return lut::DescriptorSetLayout( aWindow.device, layout );
}


lut::DescriptorSetLayout create_fullscreen_descriptor_layout(lut::VulkanWindow const& aWindow)
{
    VkDescriptorSetLayoutBinding bindings[4]{};
	// 0 = albedo, 1 = normal, 2 = material properties, 3 = depth
    for (int i = 0; i < 4; ++i)
    {
        bindings[i].binding = i; // this must match the shaders
        bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindings[i].descriptorCount = 1;
        bindings[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    }

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = sizeof(bindings) / sizeof(bindings[0]);
    layoutInfo.pBindings = bindings;

    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    if (auto const res = vkCreateDescriptorSetLayout(aWindow.device, &layoutInfo,
        nullptr, &layout); VK_SUCCESS != res)
    {
        throw lut::Error("Unable to create descriptor set layout\n"
            "vkCreateDescriptorSetLayout() returned {}", lut::to_string(res)
        );
    }

    return lut::DescriptorSetLayout(aWindow.device, layout);
}


lut::DescriptorSetLayout create_overdraw_descriptor_layout(lut::VulkanWindow const& aWindow)
{
    VkDescriptorSetLayoutBinding bindings[1]{};

    bindings[0].binding = 0; // this must match the shaders
    bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = sizeof(bindings) / sizeof(bindings[0]);
    layoutInfo.pBindings = bindings;

    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    if (auto const res = vkCreateDescriptorSetLayout(aWindow.device, &layoutInfo,
        nullptr, &layout); VK_SUCCESS != res)
    {
        throw lut::Error("Unable to create descriptor set layout\n"
            "vkCreateDescriptorSetLayout() returned {}", lut::to_string(res)
        );
    }

    return lut::DescriptorSetLayout(aWindow.device, layout);
}




// lut::DescriptorSetLayout create_fullscreen_descriptor_layout( lut::VulkanWindow const& aWindow )
// {
//     VkDescriptorSetLayoutBinding bindings[1]{};
//     bindings[0].binding = 0; // this must match the shaders
//     bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
//     bindings[0].descriptorCount = 1;
//     bindings[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

//     VkDescriptorSetLayoutCreateInfo layoutInfo{};
//     layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
//     layoutInfo.bindingCount = sizeof(bindings)/sizeof(bindings[0]);
//     layoutInfo.pBindings = bindings;

//     VkDescriptorSetLayout layout = VK_NULL_HANDLE;
//     if ( auto const res = vkCreateDescriptorSetLayout( aWindow.device, &layoutInfo, 
//         nullptr, &layout ); VK_SUCCESS != res )
//     {
//         throw lut::Error( "Unable to create descriptor set layout\n"
//         "vkCreateDescriptorSetLayout() returned {}", lut::to_string(res)
//         );
//     }
    
//     return lut::DescriptorSetLayout( aWindow.device, layout );
// }
