#pragma once
#include "Core/Module.h"

class ImGuiPass;

class ModuleEditor : public Module
{
public:
	explicit ModuleEditor(HWND hwnd);
	~ModuleEditor() override;

	bool init() override;
	void update() override;
	void render() override;

private:
	void drawSceneWindow();

	HWND hwnd = nullptr;
	std::unique_ptr<ImGuiPass> imguiPass;
};