#pragma once
#include "Core/Module.h"

class ModuleSampler : public Module
{
public:
	enum class Type : UINT
	{
		LinearWrap,
		LinearClamp,
		PointWrap,
		PointClamp,
		Count
	};

	bool init() override;

	static const char* getTypeName(Type type);

	D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(Type type) const;
	ID3D12DescriptorHeap* getHeap() const { return heap.Get(); }

private:
	ComPtr<ID3D12DescriptorHeap> heap;
	UINT descriptorSize = 0;
};