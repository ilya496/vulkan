#pragma once

#pragma once

#include <vulkan/vulkan_core.h>

#include "device.h"
#include "swap_chain.h"
#include "window.h"

#include <cassert>
#include <chrono>
#include <memory>
#include <vector>

class Renderer {
public:
  Renderer(Window &window, Device &device);
  ~Renderer();

  Renderer(const Renderer &) = delete;
  Renderer &operator=(const Renderer &) = delete;

  VkRenderPass getSwapChainRenderPass() const {
    return swapChain->getRenderPass();
  }

  float getAspectRatio() const { return swapChain->extentAspectRatio(); }

  bool isFrameInProgress() const { return isFrameStarted; }

  VkCommandBuffer getCurrentCommandBuffer() const {
    assert(isFrameStarted &&
           "Cannot get command buffer when frame is not in progress");
    return commandBuffers[currentFrameIndex];
  }

  int getFrameIndex() const {
    assert(isFrameStarted &&
           "Cannot get frame index while fram is not in progress");
    return currentFrameIndex;
  }

  VkCommandBuffer beginFrame();
  void endFrame();
  void beginSwapChainRenderPass(VkCommandBuffer commandBuffer);
  void endSwapChainRenderPass(VkCommandBuffer commandBuffer);

private:
  void createCommandBuffers();
  void freeCommandBuffers();
  void recreateSwapChain();
  void handleWindowResize();

  Window &window;
  Device &device;
  std::unique_ptr<SwapChain> swapChain;
  std::vector<VkCommandBuffer> commandBuffers;

  uint32_t currentImageIndex = 0;
  int currentFrameIndex = 0;
  bool isFrameStarted = false;

  bool isResizing = false;
  std::chrono::steady_clock::time_point lastResizeTime{};
};
