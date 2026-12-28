#pragma once
#include "Scene/TinyGltf.h"

namespace GltfUtils
{
bool loadAccessorData(uint8_t* data, size_t elemSize, size_t stride, size_t elemCount, const tinygltf::Model& model,
                      int accessorIndex);

bool loadAccessorData(uint8_t* data, size_t elemSize, size_t stride, size_t elemCount, const tinygltf::Model& model,
                      const std::map<std::string, int>& attributes, const char* accessorName);
} 