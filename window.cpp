#include "window.h"
#include <GLFW/glfw3.h>
#include <cstdlib>
#include <iostream>

static void exitWithGlfwError(const char *message) {
  const char *description = nullptr;
  glfwGetError(&description);
  std::cerr << message << ": " << (description ? description : "unknown error")
            << std::endl;
  glfwTerminate();
  std::exit(EXIT_FAILURE);
}

Window::Window(int w, int h, std::string title)
    : width(w), height(h), title(title) {
  initWindow();
}

Window::~Window() {
  glfwDestroyWindow(window);
  glfwTerminate();
}

void Window::framebufferResizedCallback(GLFWwindow *glfwWindow, int width,
                                        int height) {
  Window *window =
      reinterpret_cast<Window *>(glfwGetWindowUserPointer(glfwWindow));
  window->framebufferResized = true;
  window->width = width;
  window->height = height;
}

void Window::initWindow() {
  // glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);

  // Use the Vulkan loader this program is linked to. GLFW's own search doesn't
  // find the one from Homebrew on Apple Silicon Macs
  glfwInitVulkanLoader(vkGetInstanceProcAddr);

  if (!glfwInit())
    exitWithGlfwError("Failed to initialize GLFW");

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

  window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
  if (!window)
    exitWithGlfwError("Failed to create window");

  glfwSetWindowUserPointer(window, this);
  glfwSetWindowSizeCallback(window, framebufferResizedCallback);
}

void Window::createWindowSurface(VkInstance instance, VkSurfaceKHR *surface) {
  if (glfwCreateWindowSurface(instance, window, nullptr, surface) !=
      VK_SUCCESS) {
    std::cerr << "Failed to create window surface\n";
  }
}
