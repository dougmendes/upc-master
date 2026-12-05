#include "Globals.h"
#include "Core/Application.h"
#include "Platform/ModuleInput.h"
#include "Render/D3D12Module.h"
#include "Scene/ModuleScene.h"
#include "Render/ModuleResources.h"
#include "Render/ModuleShaderDescriptors.h"
#include "Render/ModuleSampler.h"
#include "Editor/ModuleEditor.h"
#include "Scene/ModuleCamera.h"


Application::Application(int argc, wchar_t** argv, void* hWnd)
{
    modules.push_back(new ModuleInput((HWND)hWnd));
    d3d12 = new D3D12Module((HWND)hWnd);
    modules.push_back(d3d12);
    resources = new ModuleResources();
    modules.push_back(resources);
    shaderDescriptors = new ModuleShaderDescriptors();
    modules.push_back(shaderDescriptors);
    sampler = new ModuleSampler();
    modules.push_back(sampler);
    camera = new ModuleCamera();
    modules.push_back(camera);
    scene = new ModuleScene();
    modules.push_back(scene);
    modules.push_back(new ModuleEditor((HWND)hWnd));
}

Application::~Application()
{
    cleanUp();

	for(auto it = modules.rbegin(); it != modules.rend(); ++it)
    {
        delete *it;
    }
}
 
bool Application::init()
{
	bool ret = true;

	for(auto it = modules.begin(); it != modules.end() && ret; ++it)
		ret = (*it)->init();

    lastMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	return ret;
}

void Application::update()
{
    using namespace std::chrono_literals;

    // Update milis
    uint64_t currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedMilis = currentMilis - lastMilis;
    lastMilis = currentMilis;
    tickSum -= tickList[tickIndex];
    tickSum += elapsedMilis;
    tickList[tickIndex] = elapsedMilis;
    tickIndex = (tickIndex + 1) % MAX_FPS_TICKS;

    if (!app->paused)
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->preRender();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->render();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->postRender();
    }
}

bool Application::cleanUp()
{
	bool ret = true;

	for(auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
		ret = (*it)->cleanUp();

	return ret;
}
