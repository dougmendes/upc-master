#pragma once

#include "Globals.h"

#include <array>
#include <vector>
#include <chrono>

class Module;
class D3D12Module;
class ModuleResources;
class ModuleShaderDescriptors;
class ModuleSampler;
class ModuleScene;
class ModuleCamera;

class Application
{
public:

	Application(int argc, wchar_t** argv, void* hWnd);
	~Application();

	bool         init();
	void         update();
	bool         cleanUp();

    float                       getFPS() const { return 1000.0f * float(MAX_FPS_TICKS) / tickSum; }
    float                       getAvgElapsedMs() const { return tickSum / float(MAX_FPS_TICKS); }
    uint64_t                    getElapsedMilis() const { return elapsedMilis; }
    D3D12Module* getD3D12() const { return d3d12; }
    ModuleSampler* getSampler() const { return sampler; }
    ModuleShaderDescriptors* getShaderDescriptors() const { return shaderDescriptors; }
    ModuleResources* getResources() const { return resources; }
    ModuleScene* getScene() const { return scene; }
    ModuleCamera* getCamera() const { return camera; }
    bool                        isPaused() const { return paused; }
    bool                        setPaused(bool p) { paused = p; return paused; }

private:
    enum { MAX_FPS_TICKS = 30 };
    typedef std::array<uint64_t, MAX_FPS_TICKS> TickList;

    std::vector<Module*> modules;
    D3D12Module* d3d12 = nullptr;
    ModuleResources* resources = nullptr;
    ModuleShaderDescriptors* shaderDescriptors = nullptr;
    ModuleSampler* sampler = nullptr;
    ModuleScene* scene = nullptr;
    ModuleCamera* camera = nullptr;
    uint64_t  lastMilis = 0;
    TickList  tickList = {};
    uint64_t  tickIndex = 0;
    uint64_t  tickSum = 0;
    uint64_t  elapsedMilis = 0;
    bool      paused = false;
};

extern Application* app;
