#include "Globals.h"
#include "Editor/ModuleEditor.h"
#include "Core/Application.h"
#include "Render/D3D12Module.h"
#include "Render/ModuleShaderDescriptors.h"
#include "Render/ModuleSampler.h"
#include "Scene/ModuleScene.h"
#include "Editor/ImGuiPass.h"

ModuleEditor::ModuleEditor(HWND hwnd) : hwnd(hwnd)
{
}
ModuleEditor::~ModuleEditor() = default;

bool ModuleEditor::init()
{
	ModuleShaderDescriptors* shaderDescriptors = app->getShaderDescriptors();
	const UINT fontDescriptor = shaderDescriptors->allocateDescriptor();
	if (fontDescriptor == ModuleShaderDescriptors::INVALID_INDEX)
	{
		return false;
	}

	imguiPass = std::make_unique<ImGuiPass>(app->getD3D12()->getDevice(),
	                                        hwnd,
	                                        shaderDescriptors->getCPUHandle(fontDescriptor),
	                                        shaderDescriptors->getGPUHandle(fontDescriptor));
	return true;
}

void ModuleEditor::update()
{
	imguiPass->startFrame();
	drawSceneWindow();
}

void ModuleEditor::render()
{
	ID3D12GraphicsCommandList* commandList = app->getD3D12()->getCommandList();

	ID3D12DescriptorHeap* descriptorHeaps[] = {app->getShaderDescriptors()->getHeap()};
	commandList->SetDescriptorHeaps(_countof(descriptorHeaps), descriptorHeaps);

	imguiPass->record(commandList);
}

void ModuleEditor::drawSceneWindow()
{
	ModuleScene::Settings& settings = app->getScene()->getSettings();

	ImGui::Begin("Scene");

	ImGui::Text("FPS: %.1f (%.2f ms)", app->getFPS(), app->getAvgElapsedMs());
	ImGui::Separator();

	ImGui::Checkbox("Show grid", &settings.showGrid);
	ImGui::Checkbox("Show axis", &settings.showAxis);

	if (ImGui::BeginCombo("Texture sampler", ModuleSampler::getTypeName(settings.samplerType)))
	{
		for (UINT i = 0; i < static_cast<UINT>(ModuleSampler::Type::Count); ++i)
		{
			const ModuleSampler::Type type = static_cast<ModuleSampler::Type>(i);
			if (ImGui::Selectable(ModuleSampler::getTypeName(type), type == settings.samplerType))
			{
				settings.samplerType = type;
			}
		}
		ImGui::EndCombo();
	}

	ImGui::End();
}