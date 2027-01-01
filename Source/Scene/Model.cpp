#include "Globals.h"
#include "Scene/Model.h"
#include "Scene/TinyGltf.h"

#include <algorithm>
#include <filesystem>

bool Model::load(const char* assetFileName)
{
	meshes.clear();
	materials.clear();

	const std::filesystem::path path(assetFileName);
	const bool isBinary = path.extension() == ".glb";

	tinygltf::TinyGLTF loader;
	tinygltf::Model model;
	std::string error, warning;
	const bool loaded = isBinary ? loader.LoadBinaryFromFile(&model, &error, &warning, assetFileName)
	                             : loader.LoadASCIIFromFile(&model, &error, &warning, assetFileName);

	if (!warning.empty())
	{
		LOG("Warning loading %s: %s", assetFileName, warning.c_str());
	}
	if (!loaded)
	{
		LOG("Error loading %s: %s", assetFileName, error.c_str());
		return false;
	}

	// Materials keep the glTF order, so each mesh can use its material index directly
	model.materials.emplace_back(); // default material, for primitives without one
	const std::string basePath = path.parent_path().string();
	for (const tinygltf::Material& gltfMaterial : model.materials)
	{
		Material material;
		if (!material.load(model, gltfMaterial.pbrMetallicRoughness, basePath.c_str())) return false;
		materials.push_back(std::move(material));
	}

	for (const tinygltf::Mesh& gltfMesh : model.meshes)
	{
		for (const tinygltf::Primitive& primitive : gltfMesh.primitives)
		{
			Mesh mesh;
			if (!mesh.load(model, primitive)) continue;

			if (meshes.empty())
				bounds = mesh.getBounds();
			else
				BoundingSphere::CreateMerged(bounds, bounds, mesh.getBounds());
			meshes.push_back(std::move(mesh));
		}
	}

	LOG("Loaded %s: %zu meshes, %zu materials", assetFileName, meshes.size(), materials.size() - 1);
	return !meshes.empty();
}

const Material& Model::getMaterial(const Mesh& mesh) const
{
	const int index = mesh.getMaterialIndex();
	return index >= 0 ? materials[index] : materials.back();
}

BoundingSphere Model::getWorldBounds() const
{
	BoundingSphere worldBounds;
	bounds.Transform(worldBounds, getModelMatrix());
	return worldBounds;
}

void Model::setTransform(const Transform& newTransform)
{
	constexpr float MIN_SCALE = 0.001f; // a zero scale has no inverse, and the normal matrix needs it

	transform = newTransform;
	transform.scale.x = std::max(transform.scale.x, MIN_SCALE);
	transform.scale.y = std::max(transform.scale.y, MIN_SCALE);
	transform.scale.z = std::max(transform.scale.z, MIN_SCALE);
}