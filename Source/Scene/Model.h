#pragma once
#include "Globals.h"
#include "Scene/Material.h"
#include "Scene/Mesh.h"
#include "Scene/Transform.h"

#include <vector>

class Model
{
public:
	bool load(const char* assetFileName);

	const std::vector<Mesh>& getMeshes() const { return meshes; }
	const Material& getMaterial(const Mesh& mesh) const;

	const Transform& getTransform() const { return transform; }
	void setTransform(const Transform& newTransform);
	Matrix getModelMatrix() const { return transform.getMatrix(); }

private:
	std::vector<Mesh> meshes;
	std::vector<Material> materials; // the last one is the default material
	Transform transform;
};