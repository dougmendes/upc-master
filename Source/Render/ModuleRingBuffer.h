#pragma once
#include "Core/Module.h"


class ModuleRingBuffer : public Module
{

public:
	struct Allocation
	{
		void* cpuPointer = nullptr;
		D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = 0;
	};

	bool init() override;
	void preRender() override;

	Allocation allocateBuffer(size_t size);

private:
	static constexpr size_t BUFFER_SIZE = 10 * 1024 * 1024; // 10MB

	ComPtr<ID3D12Resource> buffer;
	size_t head = 0;
	size_t tail = 0;
	uint8_t* mappedData = nullptr;
	size_t allocatedInFrame[FRAMES_IN_FLIGHT] = {};
	size_t totalAllocated = 0;
};
