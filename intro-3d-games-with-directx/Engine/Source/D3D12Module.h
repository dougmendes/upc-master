#pragma once
#include "Module.h"
#include <dxgi1_6.h>

class D3D12Module : public Module
{
public:
	D3D12Module(HWND hwnd);

	virtual bool init() override;
	virtual bool cleanUp() override;
	void preRender() override;
	void render() override;
	void postRender() override;
	void resize();

private:
	bool createFactory();
	bool selectAdapter();
	bool createDevice();
	bool createCommandQueue();
	bool createSwapChain(UINT width, UINT height);
	bool createRenderTargets();
	bool createCommandObjects();
	bool createFence();
	bool waitForFence(UINT64 value);
	bool flush();
	bool createRenderTargetViews();

	HWND hwnd = nullptr;
	UINT rtvDescriptorSize = 0;
	UINT frameIndex = 0;
	UINT64 fenceValue = 0;
	UINT64 fenceValues[FRAMES_IN_FLIGHT] = {};
	HANDLE fenceEvent = nullptr;

	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter1> adapter;
	ComPtr<ID3D12Device> device;
	ComPtr<ID3D12CommandQueue> commandQueue;
	ComPtr<IDXGISwapChain3> swapChain;
	ComPtr<ID3D12DescriptorHeap> rtvHeap;
	ComPtr<ID3D12Resource> backBuffers[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12CommandAllocator> commandAllocators[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<ID3D12Fence> fence;

};

