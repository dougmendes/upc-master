#pragma once
#include "Core/Module.h"

class ModuleShaderDescriptors : public Module
{
public:
	static constexpr UINT INVALID_INDEX = UINT_MAX;

	bool init() override;

	UINT allocateDescriptor();
	UINT createSRV(ID3D12Resource* resource);
	UINT createNullTexture2DSRV();
	void reset() { nextFreeSlot = 0; }

	D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(UINT index) const;
	D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(UINT index) const;
	ID3D12DescriptorHeap* getHeap() const { return heap.Get(); }

private:
	static constexpr UINT MAX_DESCRIPTORS = 256;

	ComPtr<ID3D12DescriptorHeap> heap;
	UINT descriptorSize = 0;
	UINT nextFreeSlot = 0;
};