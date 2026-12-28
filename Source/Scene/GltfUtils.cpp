#include "Globals.h"
#include "Scene/GltfUtils.h"

namespace GltfUtils
{
bool loadAccessorData(uint8_t* data, size_t elemSize, size_t stride, size_t elemCount, const tinygltf::Model& model,
                      int accessorIndex)
{
	if (accessorIndex < 0 || accessorIndex >= int(model.accessors.size())) return false;

	const tinygltf::Accessor& accessor = model.accessors[accessorIndex];
	if (elemCount == 0 || accessor.count != elemCount) return false;

	if (accessor.bufferView < 0 || accessor.sparse.isSparse) return false;

	const int componentSize = tinygltf::GetComponentSizeInBytes(accessor.componentType);
	const int componentCount = tinygltf::GetNumComponentsInType(accessor.type);
	if (componentSize <= 0 || componentCount <= 0 || elemSize != size_t(componentSize) * componentCount) return false;

	const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
	const tinygltf::Buffer& buffer = model.buffers[bufferView.buffer];

	const int srcStride = accessor.ByteStride(bufferView);
	if (srcStride <= 0) return false;

	const size_t srcOffset = bufferView.byteOffset + accessor.byteOffset;
	if (srcOffset + (elemCount - 1) * srcStride + elemSize > buffer.data.size()) return false;

	const uint8_t* src = buffer.data.data() + srcOffset;
	for (size_t i = 0; i < elemCount; ++i)
		memcpy(data + i * stride, src + i * srcStride, elemSize);

	return true;
}

bool loadAccessorData(uint8_t* data, size_t elemSize, size_t stride, size_t elemCount, const tinygltf::Model& model,
                      const std::map<std::string, int>& attributes, const char* accessorName)
{
	const auto it = attributes.find(accessorName);
	if (it == attributes.end()) return false;

	// The same size can hide a different type, so check it explicitly
	if (model.accessors[it->second].componentType != TINYGLTF_COMPONENT_TYPE_FLOAT) return false;

	return loadAccessorData(data, elemSize, stride, elemCount, model, it->second);
}
} // namespace GltfUtils