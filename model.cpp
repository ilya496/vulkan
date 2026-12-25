#include "model.h"
#include "utils.h"
#include <cstddef>
#include <vulkan/vulkan_core.h>

#include <tiny_obj_c.h>

#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>

Model::Model(Device &device, const Model::Builder &builder) : device(device) {
  createVertexBuffers(builder.vertices);
  createIndexBuffers(builder.indices);
}

Model::~Model() {}

std::unique_ptr<Model> Model::createModelFromFile(Device &device,
                                                  const std::string &filepath) {
  Model::Builder builder{};
  builder.loadModal(filepath);
  std::cout << "Vertex count: " << builder.vertices.size() << '\n';
  return std::make_unique<Model>(device, builder);
}

void Model::createVertexBuffers(const std::vector<Vertex> &vertices) {
  vertexCount = static_cast<uint32_t>(vertices.size());

  assert(vertexCount >= 3 && "Vertex count must be at least 3\n");

  VkDeviceSize bufferSize = sizeof(vertices[0]) * vertexCount;
  uint32_t vertexSize = sizeof(vertices[0]);

  Buffer stagingBuffer{
      device,
      vertexSize,
      vertexCount,
      VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
          VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
  };

  stagingBuffer.map();
  stagingBuffer.writeToBuffer((void *)vertices.data());

  vertexBuffer = std::make_unique<Buffer>(device, vertexSize, vertexCount,
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                          VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

  device.copyBuffer(stagingBuffer.getBuffer(), vertexBuffer->getBuffer(),
                    bufferSize);
}

void Model::createIndexBuffers(const std::vector<uint32_t> &indices) {
  indexCount = static_cast<uint32_t>(indices.size());
  hasIndexBuffer = indexCount > 0;

  if (!hasIndexBuffer)
    return;

  VkDeviceSize bufferSize = sizeof(indices[0]) * indexCount;
  uint32_t indexSize = sizeof(indices[0]);

  Buffer stagingBuffer{device, indexSize, indexCount,
                       VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                       VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                           VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};

  stagingBuffer.map();
  stagingBuffer.writeToBuffer((void *)indices.data());

  indexBuffer = std::make_unique<Buffer>(device, indexSize, indexCount,
                                         VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
                                             VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                         VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

  device.copyBuffer(stagingBuffer.getBuffer(), indexBuffer->getBuffer(),
                    bufferSize);
}

void Model::bind(VkCommandBuffer commandBuffer) {
  VkBuffer buffers[] = {vertexBuffer->getBuffer()};
  VkDeviceSize offsets[] = {0};
  vkCmdBindVertexBuffers(commandBuffer, 0, 1, buffers, offsets);

  if (hasIndexBuffer) {
    vkCmdBindIndexBuffer(commandBuffer, indexBuffer->getBuffer(), 0,
                         VK_INDEX_TYPE_UINT32);
  }
}

void Model::draw(VkCommandBuffer commandBuffer) {
  if (hasIndexBuffer) {
    vkCmdDrawIndexed(commandBuffer, indexCount, 1, 0, 0, 0);
  } else {
    vkCmdDraw(commandBuffer, vertexCount, 1, 0, 0);
  }
}

std::vector<VkVertexInputBindingDescription>
Model::Vertex::getBindingDescriptions() {
  std::vector<VkVertexInputBindingDescription> bindingDescriptions(1);

  bindingDescriptions[0].binding = 0;
  bindingDescriptions[0].stride = sizeof(Vertex);
  bindingDescriptions[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

  return bindingDescriptions;
}

std::vector<VkVertexInputAttributeDescription>
Model::Vertex::getAttributeDescriptions() {
  std::vector<VkVertexInputAttributeDescription> attributeDescriptions(4);

  attributeDescriptions[0].binding = 0;
  attributeDescriptions[0].location = 0;
  attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
  attributeDescriptions[0].offset = offsetof(Vertex, position);

  attributeDescriptions[1].binding = 0;
  attributeDescriptions[1].location = 1;
  attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
  attributeDescriptions[1].offset = offsetof(Vertex, color);

  attributeDescriptions[2].binding = 0;
  attributeDescriptions[2].location = 2;
  attributeDescriptions[2].format = VK_FORMAT_R32G32B32_SFLOAT;
  attributeDescriptions[2].offset = offsetof(Vertex, normal);

  attributeDescriptions[3].binding = 0;
  attributeDescriptions[3].location = 3;
  attributeDescriptions[3].format = VK_FORMAT_R32G32_SFLOAT;
  attributeDescriptions[3].offset = offsetof(Vertex, uv);

  return attributeDescriptions;
}

void Model::Builder::loadModal(const std::string &filepath) {
  // Default config triangulates faces and fills missing vertex colors with
  // white
  tobj_load_config config = tobj_default_config();
  tobj_scene_f scene{};
  tobj_diag diag{};

  tobj_result result =
      tobj_load_obj_from_file_f(&scene, filepath.c_str(), &config, &diag);

  const std::string warning = diag.warn ? diag.warn : "";
  const std::string error = diag.err ? diag.err : "";
  tobj_diag_free(&diag, nullptr);

  if (!warning.empty()) {
    std::cerr << filepath << ": " << warning << '\n';
  }

  // The scene is already freed on failure. diag.err is empty when the file
  // can't be opened, so always include the path and error code.
  if (result != TOBJ_OK) {
    throw std::runtime_error("Failed to load model '" + filepath +
                             "' (tobj_result " + std::to_string(result) + ") " +
                             error);
  }

  // Frees the scene on every exit path, including exceptions
  const std::unique_ptr<tobj_scene_f, decltype(&tobj_scene_free_f)> sceneGuard{
      &scene, tobj_scene_free_f};

  // Returns nullptr if the attribute is not present (index -1). The loader
  // doesn't validate indices against the attribute count, so check here.
  auto getAttribute = [&filepath](const tobj_real_buf_f &buffer, int index,
                                  size_t components) -> const float * {
    if (index < 0) {
      return nullptr;
    }
    const size_t offset = static_cast<size_t>(index) * components;
    if (offset + components > buffer.count) {
      throw std::runtime_error("Failed to load model '" + filepath +
                               "': face index out of range");
    }
    return buffer.ptr + offset;
  };

  vertices.clear();
  indices.clear();

  const tobj_attrib_f &attrib = scene.attrib;

  // OBJ indexes position, normal and uv separately, but Vulkan uses a single
  // index per vertex, so every distinct combination becomes one vertex.
  std::unordered_map<Vertex, uint32_t> uniqueVertices{};

  for (size_t s = 0; s < scene.num_shapes; s++) {
    const tobj_mesh_f &mesh = scene.shapes[s].mesh;

    for (size_t i = 0; i < mesh.num_indices; i++) {
      const tobj_index &index = mesh.indices[i];

      Vertex vertex{};

      if (auto *p = getAttribute(attrib.vertices, index.vertex_index, 3)) {
        vertex.position = {p[0], p[1], p[2]};
      }
      if (auto *c = getAttribute(attrib.colors, index.vertex_index, 3)) {
        vertex.color = {c[0], c[1], c[2]};
      }
      if (auto *n = getAttribute(attrib.normals, index.normal_index, 3)) {
        vertex.normal = {n[0], n[1], n[2]};
      }
      if (auto *t = getAttribute(attrib.texcoords, index.texcoord_index, 2)) {
        vertex.uv = {t[0], t[1]};
      }

      auto [it, isNew] = uniqueVertices.try_emplace(
          vertex, static_cast<uint32_t>(vertices.size()));

      if (isNew) {
        vertices.push_back(vertex);
      }

      indices.push_back(it->second);
    }
  }
}
