#include "Globals.h"
#include "Render/ModuleSampler.h"
#include "Core/Application.h"
#include "Render/D3D12Module.h"

namespace
{
D3D12_SAMPLER_DESC makeSamplerDesc(D3D12_FILTER filter, D3D12_TEXTURE_ADDRESS_MODE addressMode)
{
	D3D12_SAMPLER_DESC desc = {};
	desc.Filter = filter;
	desc.AddressU = addressMode;
	desc.AddressV = addressMode;
	desc.AddressW = addressMode;
	desc.MipLODBias = 0.0f;
	desc.MaxAnisotropy = 1;
	desc.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
	desc.MinLOD = 0.0f;
	desc.MaxLOD = D3D12_FLOAT32_MAX;
	return desc;
}
} // namespace

bool ModuleSampler::init()
{
	ID3D12Device4* device = app->getD3D12()->getDevice();
	constexpr UINT samplerCount = static_cast<UINT>(Type::Count);

	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.NumDescriptors = samplerCount;
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

	HRESULT hr = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&heap));
	if (FAILED(hr))
	{
		LOG("Failed to create sampler descriptor heap: 0x%08X", hr);
		return false;
	}
	descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

	// Same order as ModuleSampler::Type
	const D3D12_SAMPLER_DESC samplers[] = {
	    makeSamplerDesc(D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP),
	    makeSamplerDesc(D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_CLAMP),
	    makeSamplerDesc(D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_WRAP),
	    makeSamplerDesc(D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_CLAMP)};
	static_assert(_countof(samplers) == samplerCount, "Sampler descriptors must match ModuleSampler::Type");

	CD3DX12_CPU_DESCRIPTOR_HANDLE handle(heap->GetCPUDescriptorHandleForHeapStart());
	for (const D3D12_SAMPLER_DESC& sampler : samplers)
	{
		device->CreateSampler(&sampler, handle);
		handle.Offset(1, descriptorSize);
	}
	return true;
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleSampler::getGPUHandle(Type type) const
{
	return CD3DX12_GPU_DESCRIPTOR_HANDLE(
	    heap->GetGPUDescriptorHandleForHeapStart(), static_cast<INT>(type), descriptorSize);
}

const char* ModuleSampler::getTypeName(Type type)
{
	switch (type)
	{
	case Type::LinearWrap:  return "Wrap + Bilinear";
	case Type::LinearClamp: return "Clamp + Bilinear";
	case Type::PointWrap:   return "Wrap + Point";
	case Type::PointClamp:  return "Clamp + Point";
	default:                return "Unknown";
	}
}