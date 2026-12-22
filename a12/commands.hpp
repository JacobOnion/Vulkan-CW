#include "data_types.hpp"
#include <vector>
#include <cstddef>

void record_commands(
    VkCommandBuffer aCmdBuff,
    FrameTargets aTargets,
    SceneContext aContext,
    std::vector<RenderItem> const& aOpaque,
    std::vector<RenderItem> const& aTransparent,
    RenderVariants aVariants
);


void record_debug_commands(
    VkCommandBuffer aCmdBuff,
    FrameTargets aTargets,
    SceneContext aContext,
    std::vector<RenderItem> const& aOpaque,
    std::vector<RenderItem> const& aTransparent,
    RenderVariants aVariants
);


void record_overdraw_commands(
    VkCommandBuffer aCmdBuff,
    FrameTargets aTargets,
    SceneContext aContext,
    std::vector<RenderItem> const& aOpaque,
    std::vector<RenderItem> const& aTransparent,
    RenderVariants aVariants
);



void submit_commands( lut::VulkanContext const& aContext, VkCommandBuffer aCmdBuff, VkFence aFence, VkSemaphore aWaitSemaphore, VkSemaphore aSignalSemaphore );