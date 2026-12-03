#pragma once
#include "Module.h"

class DebugDrawPass;

class ModuleScene : public Module
{
public:
	ModuleScene();
	~ModuleScene() override;

	bool init() override;
	void render() override;

private:
	bool createVertexBuffer();
	bool createRootSignature();
	bool createPipelineState();

	ComPtr<ID3D12Resource> vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<ID3D12PipelineState> pipelineState;

	std::unique_ptr<DebugDrawPass> debugDraw;
};