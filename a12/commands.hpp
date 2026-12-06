#include "data_types.hpp"
#include <vector>
#include <cstddef>

void record_commands(
    VkCommandBuffer aCmdBuff,
    FrameTargets aTargets,
    SceneContext aContext,
    std::vector<RenderItem> const& aOpaque,
    std::vector<RenderItem> const& aTransparent,
    std::uint32_t aDebugView
);


void submit_commands( lut::VulkanContext const& aContext, VkCommandBuffer aCmdBuff, VkFence aFence, VkSemaphore aWaitSemaphore, VkSemaphore aSignalSemaphore );