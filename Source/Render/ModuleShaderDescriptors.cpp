#include "Globals.h"
#include "Render/ModuleShaderDescriptors.h"
#include "Core/Application.h"
#include "Render/D3D12Module.h"

bool ModuleShaderDescriptors::init()
{
	ID3D12Device4* device = app->getD3D12()->getDevice();

	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.NumDescriptors = MAX_DESCRIPTORS;
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

	HRESULT hr = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&heap));
	if (FAILED(hr))
	{
		LOG("Failed to create shader descriptor heap: 0x%08X", hr);
		return false;
	}

	descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	return true;
}

UINT ModuleShaderDescriptors::allocateDescriptor()
{
	if (nextFreeSlot >= MAX_DESCRIPTORS)
	{
		LOG("Shader descriptor heap is full (%u descriptors).", MAX_DESCRIPTORS);
		return INVALID_INDEX;
	}
	return nextFreeSlot++;
}

UINT ModuleShaderDescriptors::createSRV(ID3D12Resource* resource)
{
	const UINT index = allocateDescriptor();
	if (index != INVALID_INDEX)
	{
		app->getD3D12()->getDevice()->CreateShaderResourceView(resource, nullptr, getCPUHandle(index));
	}
	return index;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getCPUHandle(UINT index) const
{
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(heap->GetCPUDescriptorHandleForHeapStart(), index, descriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getGPUHandle(UINT index) const
{
	return CD3DX12_GPU_DESCRIPTOR_HANDLE(heap->GetGPUDescriptorHandleForHeapStart(), index, descriptorSize);
}