#pragma once
#include "Globals.h"
#include "Render/ShaderData.h"

namespace tinygltf
{
class Model;
struct PbrMetallicRoughness;
} // namespace tinygltf

class Material
{
public:
	bool load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& pbr, const char* basePath);

	const ShaderData::MaterialData& getData() const { return data; }
	UINT getTextureSRV() const { return textureSRV; }

private:
	void loadTexture(const tinygltf::Model& model, int textureIndex, const char* basePath);

	ShaderData::MaterialData data;
	ComPtr<ID3D12Resource> texture;
	UINT textureSRV = UINT_MAX;
};