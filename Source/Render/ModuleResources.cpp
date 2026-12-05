#include "Globals.h"
#include "Render/ModuleResources.h"
#include "Core/Application.h"
#include "Render/D3D12Module.h"
#include "DirectXTex.h"

#include <filesystem>
#include <vector>

bool ModuleResources::init()
{
	ID3D12Device4* device = app->getD3D12()->getDevice();

	HRESULT hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator));
	if (FAILED(hr))
	{
		LOG("Failed to create resources command allocator: 0x%08X", hr);
		return false;
	}

	hr = device->CreateCommandList1(
	    0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList));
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
	ComPtr<ID3D12Resource> buffer = createBuffer(size, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
	if (!buffer)
	{
		return nullptr;
	}

	BYTE* pData = nullptr;
	CD3DX12_RANGE readRange(0, 0);
	HRESULT hr = buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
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
	ComPtr<ID3D12Resource> buffer = createBuffer(size, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COPY_DEST);
	ComPtr<ID3D12Resource> stagingBuffer = createUploadBuffer(data, size);
	if (!buffer || !stagingBuffer || !beginCommands())
	{
		return nullptr;
	}

	commandList->CopyResource(buffer.Get(), stagingBuffer.Get());

	if (!executeCommandsAndWait())
	{
		return nullptr;
	}
	return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createTextureFromFile(const wchar_t* filePath)
{
	// 1. Load the image with DirectXTex
	DirectX::ScratchImage image;
	const std::wstring extension = std::filesystem::path(filePath).extension().wstring();
	HRESULT hr = E_FAIL;
	if (_wcsicmp(extension.c_str(), L".dds") == 0)
	{
		hr = DirectX::LoadFromDDSFile(filePath, DirectX::DDS_FLAGS_NONE, nullptr, image);
	}
	else if (_wcsicmp(extension.c_str(), L".tga") == 0)
	{
		hr = DirectX::LoadFromTGAFile(filePath, nullptr, image);
	}
	else
	{
		hr = DirectX::LoadFromWICFile(filePath, DirectX::WIC_FLAGS_NONE, nullptr, image);
	}
	if (FAILED(hr))
	{
		LOG("Failed to load texture %ls: 0x%08X", filePath, hr);
		return nullptr;
	}

	// 2. Generate the full mip chain if the file has only one level
	if (image.GetMetadata().mipLevels == 1 && !DirectX::IsCompressed(image.GetMetadata().format))
	{
		DirectX::ScratchImage mipChain;
		hr = DirectX::GenerateMipMaps(
		    image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_DEFAULT, 0, mipChain);
		if (FAILED(hr))
		{
			LOG("Failed to generate mipmaps for %ls: 0x%08X", filePath, hr);
			return nullptr;
		}
		image = std::move(mipChain);
	}
	const DirectX::TexMetadata& metadata = image.GetMetadata();

	// 3. Create the texture in the DEFAULT heap
	CD3DX12_HEAP_PROPERTIES heapProperties(D3D12_HEAP_TYPE_DEFAULT);
	CD3DX12_RESOURCE_DESC textureDesc = CD3DX12_RESOURCE_DESC::Tex2D(metadata.format,
	                                                                 static_cast<UINT64>(metadata.width),
	                                                                 static_cast<UINT>(metadata.height),
	                                                                 static_cast<UINT16>(metadata.arraySize),
	                                                                 static_cast<UINT16>(metadata.mipLevels));

	ComPtr<ID3D12Resource> texture;
	hr = app->getD3D12()->getDevice()->CreateCommittedResource(&heapProperties,
	                                                           D3D12_HEAP_FLAG_NONE,
	                                                           &textureDesc,
	                                                           D3D12_RESOURCE_STATE_COPY_DEST,
	                                                           nullptr,
	                                                           IID_PPV_ARGS(&texture));
	if (FAILED(hr))
	{
		LOG("Failed to create texture resource: 0x%08X", hr);
		return nullptr;
	}

	// 4. Create the staging buffer and describe every subresource
	const UINT subresourceCount = static_cast<UINT>(image.GetImageCount());
	ComPtr<ID3D12Resource> stagingBuffer = createBuffer(GetRequiredIntermediateSize(texture.Get(), 0, subresourceCount),
	                                                    D3D12_HEAP_TYPE_UPLOAD,
	                                                    D3D12_RESOURCE_STATE_GENERIC_READ);
	if (!stagingBuffer)
	{
		return nullptr;
	}

	std::vector<D3D12_SUBRESOURCE_DATA> subresources;
	subresources.reserve(subresourceCount);
	for (size_t item = 0; item < metadata.arraySize; ++item)
	{
		for (size_t level = 0; level < metadata.mipLevels; ++level)
		{
			const DirectX::Image* subImage = image.GetImage(level, item, 0);
			subresources.push_back({subImage->pixels,
			                        static_cast<LONG_PTR>(subImage->rowPitch),
			                        static_cast<LONG_PTR>(subImage->slicePitch)});
		}
	}

	// 5. Record the copy and the transition, then wait for the GPU
	if (!beginCommands())
	{
		return nullptr;
	}

	if (UpdateSubresources(
	        commandList.Get(), texture.Get(), stagingBuffer.Get(), 0, 0, subresourceCount, subresources.data()) == 0)
	{
		LOG("Failed to record texture upload for %ls", filePath);
		return nullptr;
	}

	CD3DX12_RESOURCE_BARRIER toShaderResource = CD3DX12_RESOURCE_BARRIER::Transition(
	    texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	commandList->ResourceBarrier(1, &toShaderResource);

	if (!executeCommandsAndWait())
	{
		return nullptr;
	}
	return texture;
}

ComPtr<ID3D12Resource> ModuleResources::createBuffer(UINT64 size, D3D12_HEAP_TYPE heapType,
                                                     D3D12_RESOURCE_STATES initialState)
{
	ComPtr<ID3D12Resource> buffer;

	CD3DX12_HEAP_PROPERTIES heapProperties(heapType);
	CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
	HRESULT hr = app->getD3D12()->getDevice()->CreateCommittedResource(
	    &heapProperties, D3D12_HEAP_FLAG_NONE, &bufferDesc, initialState, nullptr, IID_PPV_ARGS(&buffer));
	if (FAILED(hr))
	{
		LOG("Failed to create buffer: 0x%08X", hr);
		return nullptr;
	}
	return buffer;
}

bool ModuleResources::beginCommands()
{
	HRESULT hr = commandAllocator->Reset();
	if (FAILED(hr))
	{
		LOG("Failed to reset resources command allocator: 0x%08X", hr);
		return false;
	}

	hr = commandList->Reset(commandAllocator.Get(), nullptr);
	if (FAILED(hr))
	{
		LOG("Failed to reset resources command list: 0x%08X", hr);
		return false;
	}
	return true;
}

bool ModuleResources::executeCommandsAndWait()
{
	HRESULT hr = commandList->Close();
	if (FAILED(hr))
	{
		LOG("Failed to close resources command list: 0x%08X", hr);
		return false;
	}

	D3D12Module* d3d12 = app->getD3D12();
	ID3D12CommandList* lists[] = {commandList.Get()};
	d3d12->getCommandQueue()->ExecuteCommandLists(_countof(lists), lists);
	return d3d12->flush();
}