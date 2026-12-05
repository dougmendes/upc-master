#pragma once
#include "Core/Module.h"
#include "Render/ModuleSampler.h"

class DebugDrawPass;

class ModuleScene : public Module
{
public:
	ModuleScene();
	~ModuleScene() override;
	
	struct Settings
	{
		bool showGrid = true;
		bool showAxis = true;
		ModuleSampler::Type samplerType = ModuleSampler::Type::LinearWrap;
	};

	Settings& getSettings() { return settings; }
	Vector3 getBoundingCenter() const { return Vector3::Zero; }
	float getBoundingRadius() const { return boundingRadius; }

	bool init() override;
	void render() override;

private:
	bool createVertexBuffer();
	bool createRootSignature();
	bool createPipelineState();
	bool createTexture();

	UINT vertexCount = 0;
	UINT textureSRV = 0;

	float boundingRadius = 0.0f;

	Settings settings;

	ComPtr<ID3D12Resource> vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<ID3D12PipelineState> pipelineState;
	ComPtr<ID3D12Resource> texture;


	std::unique_ptr<DebugDrawPass> debugDraw;
};