#include "Globals.h"
#include "Scene/Material.h"
#include "Core/Application.h"
#include "Render/ModuleResources.h"
#include "Render/ModuleShaderDescriptors.h"
#include "Scene/TinyGltf.h"

#include <filesystem>

bool Material::load(const tinygltf::Model& model, const tinygltf::PbrMetallicRoughness& pbr, const char* basePath)
{
	const std::vector<double>& colour = pbr.baseColorFactor;
	data.diffuseColour = Vector4(float(colour[0]), float(colour[1]), float(colour[2]), float(colour[3]));

	loadTexture(model, pbr.baseColorTexture.index, basePath);
	data.hasDiffuseTex = texture ? TRUE : FALSE;

	ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
	textureSRV = texture ? descriptors->createSRV(texture.Get()) : descriptors->createNullTexture2DSRV();
	return textureSRV != ModuleShaderDescriptors::INVALID_INDEX;
}

void Material::loadTexture(const tinygltf::Model& model, int textureIndex, const char* basePath)
{
	if (textureIndex < 0) return; // The material has no texture

	const int imageIndex = model.textures[textureIndex].source;
	if (imageIndex < 0 || model.images[imageIndex].uri.empty())
	{
		LOG("Texture %d is not an external image file, using only the colour.", textureIndex);
		return;
	}

	const std::filesystem::path path = std::filesystem::path(basePath) / model.images[imageIndex].uri;
	texture = app->getResources()->createTextureFromFile(path.c_str());
}