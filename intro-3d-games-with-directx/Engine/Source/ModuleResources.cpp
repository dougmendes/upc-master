#include "Globals.h"
#include "ModuleResources.h"
#include "Application.h"
#include "D3D12Module.h"

bool ModuleResources::init()
{
	ID3D12Device4* device = app->getD3D12()->getDevice();

	HRESULT hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator));
	if (FAILED(hr))
	{
		LOG("Failed to create resources command allocator: 0x%08X", hr);
		return false;
	}

	hr = device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList));
	if (FAILED(hr))
	{
		LOG("Failed to create resources command list: 0x%08X", hr);
		return false;
	}

	return true;
}

bool ModuleResources::cleanUp()
{
	commandList.Reset();
	commandAllocator.Reset();
	return true;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size)
{
	ComPtr<ID3D12Resource> buffer;

	CD3DX12_HEAP_PROPERTIES heapProperties(D3D12_HEAP_TYPE_UPLOAD);
	CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
	HRESULT hr = app->getD3D12()->getDevice()->CreateCommittedResource(
		&heapProperties, D3D12_HEAP_FLAG_NONE, &bufferDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer));
	if (FAILED(hr))
	{
		LOG("Failed to create upload buffer: 0x%08X", hr);
		return nullptr;
	}

	BYTE* pData = nullptr;
	CD3DX12_RANGE readRange(0, 0);
	hr = buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
	if (FAILED(hr))
	{
		LOG("Failed to map upload buffer: 0x%08X", hr);
		return nullptr;
	}
	memcpy(pData, data, size);
	buffer->Unmap(0, nullptr);

	return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size)
{
	D3D12Module* d3d12 = app->getD3D12();
	ComPtr<ID3D12Resource> buffer;

	CD3DX12_HEAP_PROPERTIES heapProperties(D3D12_HEAP_TYPE_DEFAULT);
	CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
	HRESULT hr = d3d12->getDevice()->CreateCommittedResource(
		&heapProperties, D3D12_HEAP_FLAG_NONE, &bufferDesc,
		D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&buffer));
	if (FAILED(hr))
	{
		LOG("Failed to create default buffer: 0x%08X", hr);
		return nullptr;
	}

	ComPtr<ID3D12Resource> stagingBuffer = createUploadBuffer(data, size);
	if (!stagingBuffer)
	{
		return nullptr;
	}

	hr = commandAllocator->Reset();
	if (FAILED(hr))
	{
		LOG("Failed to reset resources command allocator: 0x%08X", hr);
		return nullptr;
	}

	hr = commandList->Reset(commandAllocator.Get(), nullptr);
	if (FAILED(hr))
	{
		LOG("Failed to reset resources command list: 0x%08X", hr);
		return nullptr;
	}

	commandList->CopyResource(buffer.Get(), stagingBuffer.Get());

	hr = commandList->Close();
	if (FAILED(hr))
	{
		LOG("Failed to close resources command list: 0x%08X", hr);
		return nullptr;
	}

	ID3D12CommandList* lists[] = { commandList.Get() };
	d3d12->getCommandQueue()->ExecuteCommandLists(_countof(lists), lists);

	if (!d3d12->flush())
	{
		return nullptr;
	}

	return buffer;
}