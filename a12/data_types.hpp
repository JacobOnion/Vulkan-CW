#include "../labut2/load.hpp"
#include "../labut2/error.hpp"
#include "../labut2/synch.hpp"
#include "../labut2/vkimage.hpp"
#include "../labut2/commands.hpp"
#include "../labut2/textures.hpp"
#include "../labut2/vkobject.hpp"
#include "../labut2/to_string.hpp"
#include "../labut2/descriptors.hpp"
#include "../labut2/vulkan_window.hpp"

#include <glm/glm.hpp>

#pragma once

namespace lut = labut2;

// Image and view of given buffer
struct ImageAndView
{
    VkImage image;
    VkImageView view;
};


// Holds data for projecting camera into world space
struct SceneUniform
{
    glm::mat4 camera;
    glm::mat4 projection;
    glm::mat4 projCam;
};


// The images we will be rendering to
struct FrameTargets
{
    ImageAndView const& color;
    ImageAndView const& depth;
    VkExtent2D const& extent;
};


// Scene data shared across all draw calls
struct SceneContext
{
    VkPipelineLayout pipelineLayout;
    VkBuffer sceneUBO;
    VkDescriptorSet sceneDescriptors;
    SceneUniform const& uniform;
};

// One item to draw
struct RenderItem
{
    VkPipeline pipe;
    VkBuffer index; //new
    VkBuffer pos;
    VkBuffer norm; // new
    VkBuffer tex;
    std::uint32_t vertCount;
    VkDescriptorSet itemDescriptors;
};
