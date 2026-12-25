#pragma once

#include "model.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>

#include <cstddef>
#include <functional>

// Mixes the hashes of all values into seed
template <typename... Ts> void hashCombine(std::size_t &seed, const Ts &...values) {
  ((seed ^= std::hash<Ts>{}(values) + 0x9e3779b9 + (seed << 6) + (seed >> 2)),
   ...);
}

// Allows Model::Vertex to be used as a key in std::unordered_map
template <> struct std::hash<Model::Vertex> {
  std::size_t operator()(const Model::Vertex &vertex) const {
    std::size_t seed = 0;
    hashCombine(seed, vertex.position, vertex.color, vertex.normal, vertex.uv);
    return seed;
  }
};
