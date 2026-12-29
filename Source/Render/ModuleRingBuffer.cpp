#include "Globals.h"
#include "Render/ModuleRingBuffer.h"
#include "Core/Application.h"
#include "Render/ModuleResources.h"
#include "Render/D3D12Module.h"

bool ModuleRingBuffer::init()
{
	buffer = app->getResources()->createBuffer(BUFFER_SIZE, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
	if (!buffer)
	{
		return false;
	}
	
	CD3DX12_RANGE readRange(0, 0);
	HRESULT hr = buffer->Map(0, &readRange, reinterpret_cast<void**>(&mappedData));
	if (FAILED(hr))
	{
		LOG("Failed to map ring buffer: 0x%08X", hr);
		return false;
	}
	return true;
}

void ModuleRingBuffer::preRender()
{
}

ModuleRingBuffer::Allocation ModuleRingBuffer::allocateBuffer(size_t size)
{
	const size_t alignment = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;
	const size_t alignedSize = (size + (alignment - 1)) / alignment * alignment;

	Allocation temp;
	if (head + alignedSize <= BUFFER_SIZE)
	{
		temp.cpuPointer = mappedData + head;
		temp.gpuAddress = buffer->GetGPUVirtualAddress() + head;

		head += alignedSize;
		totalAllocated += alignedSize;
		allocatedInFrame[app->getD3D12()->getFrameIndex()] += alignedSize;

	}
		return temp;
}
