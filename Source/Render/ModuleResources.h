#pragma once
#include "Core/Module.h"

class ModuleResources : public Module
{
public:
	bool init() override;
	bool cleanUp() override;

	ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size);
	ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size);
	ComPtr<ID3D12Resource> createTextureFromFile(const wchar_t* filePath);

private:
	ComPtr<ID3D12Resource> createBuffer(UINT64 size, D3D12_HEAP_TYPE heapType, D3D12_RESOURCE_STATES initialState);
	bool beginCommands();
	bool executeCommandsAndWait();

	ComPtr<ID3D12CommandAllocator> commandAllocator;
	ComPtr<ID3D12GraphicsCommandList> commandList;
};