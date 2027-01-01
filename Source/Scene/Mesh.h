#pragma once
#include "Globals.h"

namespace tinygltf
{
class Model;
struct Primitive;
} // namespace tinygltf

// One Mesh per glTF primitive
class Mesh
{
public:
	// Must match the input layout in ModuleScene::createPipelineState
	struct Vertex
	{
		Vector3 position;
		Vector2 texCoord0;
		Vector3 normal = Vector3::UnitY;
	};

	bool load(const tinygltf::Model& model, const tinygltf::Primitive& primitive);
	void draw(ID3D12GraphicsCommandList* commandList) const;

	UINT getNumVertices() const { return numVertices; }
	UINT getNumIndices() const { return numIndices; }
	UINT getIndexElementSize() const { return indexElementSize; }
	int getMaterialIndex() const { return materialIndex; }
	const BoundingSphere& getBounds() const { return bounds; }

private:
	bool loadVertices(const tinygltf::Model& model, const tinygltf::Primitive& primitive);
	bool loadIndices(const tinygltf::Model& model, const tinygltf::Primitive& primitive);

	ComPtr<ID3D12Resource> vertexBuffer;
	ComPtr<ID3D12Resource> indexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
	D3D12_INDEX_BUFFER_VIEW indexBufferView = {};

	UINT numVertices = 0;
	UINT numIndices = 0;
	UINT indexElementSize = 0;
	int materialIndex = -1;
	BoundingSphere bounds; // in object space
};