#pragma once
#include "Core/Module.h"
#include "Render/ModuleSampler.h"
#include "Scene/Model.h"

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
	Model& getModel() { return model; }
	Vector3 getBoundingCenter() const { return model.getWorldBounds().Center; }
	float getBoundingRadius() const { return model.getWorldBounds().Radius; }

	bool init() override;
	void render() override;

private:
	bool loadModel();
	bool createRootSignature();
	bool createPipelineState();

	Settings settings;
	Model model;

	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<ID3D12PipelineState> pipelineState;

	std::unique_ptr<DebugDrawPass> debugDraw;
};