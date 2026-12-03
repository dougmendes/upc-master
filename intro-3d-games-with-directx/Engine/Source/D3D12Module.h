#pragma once
#include "Module.h"
#include <dxgi1_6.h>

class D3D12Module : public Module
{
public:
	D3D12Module(HWND hwnd);

	bool flush();
	virtual bool init() override;
	virtual bool cleanUp() override;
	void preRender() override;
	void postRender() override;
	void resize();

	ID3D12Device4* getDevice() const { return device.Get(); }
	ID3D12CommandQueue* getCommandQueue() const { return commandQueue.Get(); }
	ID3D12GraphicsCommandList* getCommandList() const { return commandList.Get(); }
	ID3D12CommandAllocator* getCommandAllocator() const { return commandAllocators[frameIndex].Get(); }
	ID3D12Resource* getBackBuffer() const { return backBuffers[frameIndex].Get(); }
	D3D12_CPU_DESCRIPTOR_HANDLE getRenderTargetDescriptor() const;
	D3D12_CPU_DESCRIPTOR_HANDLE getDepthStencilDescriptor() const { return dsvHeap->GetCPUDescriptorHandleForHeapStart(); }
	UINT getWindowWidth() const { return windowWidth; }
	UINT getWindowHeight() const { return windowHeight; }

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
	bool createRenderTargetViews();
	bool createDepthStencilHeap();
	bool createDepthStencilBuffer();

	HWND hwnd = nullptr;
	UINT rtvDescriptorSize = 0;
	UINT frameIndex = 0;
	UINT windowWidth = 0;
	UINT windowHeight = 0;
	UINT64 fenceValue = 0;
	UINT64 fenceValues[FRAMES_IN_FLIGHT] = {};
	HANDLE fenceEvent = nullptr;

	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter1> adapter;
	ComPtr<ID3D12Device4> device;
	ComPtr<ID3D12CommandQueue> commandQueue;
	ComPtr<IDXGISwapChain3> swapChain;
	ComPtr<ID3D12DescriptorHeap> rtvHeap;
	ComPtr<ID3D12DescriptorHeap> dsvHeap;
	ComPtr<ID3D12Resource> depthStencilBuffer;
	ComPtr<ID3D12Resource> backBuffers[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12CommandAllocator> commandAllocators[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<ID3D12Fence> fence;

};

