#pragma once
#include "Module.h"

class ModuleResources : public Module
{
public:
	bool init() override;
	bool cleanUp() override;

	ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size);
	ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size);

private:
	ComPtr<ID3D12CommandAllocator> commandAllocator;
	ComPtr<ID3D12GraphicsCommandList> commandList;
};