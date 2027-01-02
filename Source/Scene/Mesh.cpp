#include "Globals.h"
#include "Scene/Mesh.h"
#include "Core/Application.h"
#include "Render/ModuleResources.h"
#include "Scene/GltfUtils.h"

#include <vector>

static_assert(sizeof(Mesh::Vertex) == 32, "Mesh::Vertex must match the input layout");

bool Mesh::load(const tinygltf::Model& model, const tinygltf::Primitive& primitive)
{
	if (primitive.mode != TINYGLTF_MODE_TRIANGLES)
	{
		LOG("Skipping primitive: mode %d is not supported, only triangles.", primitive.mode);
		return false;
	}

	materialIndex = primitive.material;
	return loadVertices(model, primitive) && loadIndices(model, primitive);
}

void Mesh::draw(ID3D12GraphicsCommandList* commandList) const
{
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

	if (numIndices > 0)
	{
		commandList->IASetIndexBuffer(&indexBufferView);
		commandList->DrawIndexedInstanced(numIndices, 1, 0, 0, 0);
	}
	else
	{
		commandList->DrawInstanced(numVertices, 1, 0, 0);
	}
}

bool Mesh::loadVertices(const tinygltf::Model& model, const tinygltf::Primitive& primitive)
{
	const auto itPosition = primitive.attributes.find("POSITION");
	if (itPosition == primitive.attributes.end())
	{
		LOG("Skipping primitive: it has no POSITION attribute.");
		return false;
	}

	numVertices = UINT(model.accessors[itPosition->second].count);
	std::vector<Vertex> vertices(numVertices);
	uint8_t* vertexData = reinterpret_cast<uint8_t*>(vertices.data());

	if (!GltfUtils::loadAccessorData(vertexData + offsetof(Vertex, position),
	                                 sizeof(Vector3),
	                                 sizeof(Vertex),
	                                 numVertices,
	                                 model,
	                                 primitive.attributes,
	                                 "POSITION"))
	{
		LOG("Failed to load POSITION.");
		return false;
	}

	BoundingSphere::CreateFromPoints(bounds, numVertices, &vertices[0].position, sizeof(Vertex));

	// Optional attributes: if missing, the Vertex defaults are kept
	GltfUtils::loadAccessorData(vertexData + offsetof(Vertex, texCoord0),
	                            sizeof(Vector2),
	                            sizeof(Vertex),
	                            numVertices,
	                            model,
	                            primitive.attributes,
	                            "TEXCOORD_0");
	GltfUtils::loadAccessorData(vertexData + offsetof(Vertex, normal),
	                            sizeof(Vector3),
	                            sizeof(Vertex),
	                            numVertices,
	                            model,
	                            primitive.attributes,
	                            "NORMAL");

	const UINT bufferSize = numVertices * sizeof(Vertex);
	vertexBuffer = app->getResources()->createDefaultBuffer(vertices.data(), bufferSize);
	if (!vertexBuffer)
	{
		LOG("Failed to create mesh vertex buffer.");
		return false;
	}

	vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = bufferSize;
	vertexBufferView.StrideInBytes = sizeof(Vertex);
	return true;
}

bool Mesh::loadIndices(const tinygltf::Model& model, const tinygltf::Primitive& primitive)
{
	if (primitive.indices < 0) return true; // Non-indexed primitive

	const tinygltf::Accessor& accessor = model.accessors[primitive.indices];
	if (accessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT &&
	    accessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT &&
	    accessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE)
	{
		LOG("Unsupported index component type: %d", accessor.componentType);
		return false;
	}

	indexElementSize = UINT(tinygltf::GetComponentSizeInBytes(accessor.componentType));
	numIndices = UINT(accessor.count);

	std::unique_ptr<uint8_t[]> indices = std::make_unique<uint8_t[]>(size_t(numIndices) * indexElementSize);
	if (!GltfUtils::loadAccessorData(
	        indices.get(), indexElementSize, indexElementSize, numIndices, model, primitive.indices))
	{
		LOG("Failed to load indices.");
		return false;
	}

	// D3D12 has no 8-bit index format, so widen to 16 bits
	if (indexElementSize == sizeof(uint8_t))
	{
		std::unique_ptr<uint8_t[]> wide = std::make_unique<uint8_t[]>(size_t(numIndices) * sizeof(uint16_t));
		uint16_t* wideIndices = reinterpret_cast<uint16_t*>(wide.get());
		for (UINT i = 0; i < numIndices; ++i)
			wideIndices[i] = indices[i];

		indices = std::move(wide);
		indexElementSize = sizeof(uint16_t);
	}

	const UINT bufferSize = numIndices * indexElementSize;
	indexBuffer = app->getResources()->createDefaultBuffer(indices.get(), bufferSize);
	if (!indexBuffer)
	{
		LOG("Failed to create mesh index buffer.");
		return false;
	}

	indexBufferView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
	indexBufferView.SizeInBytes = bufferSize;
	indexBufferView.Format = indexElementSize == sizeof(uint32_t) ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT;
	return true;
}