#include "app.h"
#include "buffer.h"
#include "descriptors.h"
#include "frame_info.h"
#include "game_object.h"
#include "keyboard_controller.h"
#include "point_light_system.h"
#include "render_system.h"
#include "swap_chain.h"
#include <memory>
#include <vulkan/vulkan_core.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <chrono>
#include <iostream>

App::App() {
  globalPool = DescriptorPool::Builder(device)
                   .setMaxSets(SwapChain::MAX_FRAMES_IN_FLIGHT)
                   .addPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                SwapChain::MAX_FRAMES_IN_FLIGHT)
                   .build();
  loadGameObjects();
}

App::~App() {}

void App::run() {
  std::vector<std::unique_ptr<Buffer>> uboBuffers(
      SwapChain::MAX_FRAMES_IN_FLIGHT);
  for (int i = 0; i < uboBuffers.size(); i++) {
    uboBuffers[i] = std::make_unique<Buffer>(
        device, sizeof(GlobalUbo), 1, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    uboBuffers[i]->map();
  }

  std::unique_ptr<DescriptorSetLayout> globalSetLayout =
      DescriptorSetLayout::Builder(device)
          .addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                      VK_SHADER_STAGE_ALL_GRAPHICS)
          .build();

  std::vector<VkDescriptorSet> globalDescriptorSets(
      SwapChain::MAX_FRAMES_IN_FLIGHT);
  for (int i = 0; i < globalDescriptorSets.size(); i++) {
    VkDescriptorBufferInfo bufferInfo = uboBuffers[i]->descriptorInfo();
    DescriptorWriter(*globalSetLayout, *globalPool)
        .writeBuffer(0, &bufferInfo)
        .build(globalDescriptorSets[i]);
  }

  RenderSystem renderSystem{device, renderer.getSwapChainRenderPass(),
                            globalSetLayout->getDescriptorSetLayout()};
  PointLightSystem pointLightSystem{device, renderer.getSwapChainRenderPass(),
                                    globalSetLayout->getDescriptorSetLayout()};

  Camera camera{};
  camera.setViewDirection(glm::vec3(0.0f), glm::vec3(0.5f, 0.0f, 1.0f));

  GameObject viewerObject = GameObject::createGameObject();
  viewerObject.transform.translation.z = -2.5f;
  KeyboardController cameraController{};

  std::cout << "maxPushConstantSize = "
            << device.properties.limits.maxPushConstantsSize << '\n';

  auto currentTime = std::chrono::high_resolution_clock::now();

  while (!window.shouldClose()) {
    glfwPollEvents();

    auto newTime = std::chrono::high_resolution_clock::now();
    float frameTime =
        std::chrono::duration<float, std::chrono::seconds::period>(newTime -
                                                                   currentTime)
            .count();
    currentTime = newTime;

    cameraController.moveInPlaneXZ(window.getGLFWwindow(), frameTime,
                                   viewerObject);
    camera.setViewYXZ(viewerObject.transform.translation,
                      viewerObject.transform.rotation);

    if (VkCommandBuffer commandBuffer = renderer.beginFrame()) {
      // after beginFrame, because it may have resized the swap chain
      float aspect = renderer.getAspectRatio();
      camera.setPerspectiveProjection(glm::radians(50.0f), aspect, 0.1f,
                                      100.0f);

      int frameIndex = renderer.getFrameIndex();
      FrameInfo frameInfo{frameIndex,
                          frameTime,
                          commandBuffer,
                          camera,
                          globalDescriptorSets[frameIndex],
                          gameObjects};

      // update
      GlobalUbo ubo{};
      ubo.projection = camera.getProjection();
      ubo.view = camera.getView();
      ubo.inverseView = camera.getInverseView();
      pointLightSystem.update(frameInfo, ubo);
      uboBuffers[frameIndex]->writeToBuffer(&ubo);
      uboBuffers[frameIndex]->flush();

      // render
      renderer.beginSwapChainRenderPass(commandBuffer);

      // order here matters
      renderSystem.renderGameObjects(frameInfo);
      pointLightSystem.render(frameInfo);

      renderer.endSwapChainRenderPass(commandBuffer);
      renderer.endFrame();
    }
  }

  vkDeviceWaitIdle(device.device());
}

void App::loadGameObjects() {
  std::shared_ptr<Model> smoothVaseModel =
      Model::createModelFromFile(device, "models/smooth_vase.obj");
  std::shared_ptr<Model> flatVaseModel =
      Model::createModelFromFile(device, "models/flat_vase.obj");
  std::shared_ptr<Model> floorModel =
      Model::createModelFromFile(device, "models/quad.obj");

  GameObject smoothVase = GameObject::createGameObject();
  smoothVase.model = smoothVaseModel;
  smoothVase.transform.translation = glm::vec3(-0.5f, 0.5f, 0.0f);
  smoothVase.transform.scale = glm::vec3(3.0f);

  GameObject flatVase = GameObject::createGameObject();
  flatVase.model = flatVaseModel;
  flatVase.transform.translation = glm::vec3(0.5f, 0.5f, 0.0f);
  flatVase.transform.scale = glm::vec3(3.0f);

  GameObject floor = GameObject::createGameObject();
  floor.model = floorModel;
  floor.transform.translation = glm::vec3(0.0f, 0.5f, 0.0f);
  floor.transform.scale = glm::vec3(3.0f);

  gameObjects.emplace(smoothVase.getId(), std::move(smoothVase));
  gameObjects.emplace(flatVase.getId(), std::move(flatVase));
  gameObjects.emplace(floor.getId(), std::move(floor));

  std::vector<glm::vec3> lightColors{{1.f, .1f, .1f}, {.1f, .1f, 1.f},
                                     {.1f, 1.f, .1f}, {1.f, 1.f, .1f},
                                     {.1f, 1.f, 1.f}, {1.f, 1.f, 1.f}};

  for (int i = 0; i < lightColors.size(); i++) {
    auto pointLight = GameObject::makePointLight(0.2f);
    pointLight.color = lightColors[i];
    auto rotateLight = glm::rotate(
        glm::mat4(1.0f), (i * glm::two_pi<float>()) / lightColors.size(),
        {0.0f, -1.0f, 0.0f});
    pointLight.transform.translation =
        glm::vec3(rotateLight * glm::vec4(-1.0f, -1.0f, -1.0f, 1.0f));
    gameObjects.emplace(pointLight.getId(), std::move(pointLight));
  }
}
