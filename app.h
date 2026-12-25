#pragma once

#include <vulkan/vulkan_core.h>

#include "descriptors.h"
#include "device.h"
#include "game_object.h"
#include "renderer.h"
#include "window.h"

class App {
public:
  static constexpr int WIDTH = 800;
  static constexpr int HEIGHT = 600;

  App();
  ~App();

  App(const App &) = delete;
  App &operator=(const App &) = delete;

  void run();

private:
  void loadGameObjects();

  Window window{WIDTH, HEIGHT, "Hello vulkan!"};
  Device device{window};
  Renderer renderer{window, device};

  std::unique_ptr<DescriptorPool> globalPool{};
  GameObject::Map gameObjects;
};
