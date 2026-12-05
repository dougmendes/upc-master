#include "Globals.h"
#include "Render/D3D12Module.h"

D3D12Module::D3D12Module(HWND hwnd) : hwnd(hwnd)
{
}

void EnableDebugLayer()
{
#ifdef _DEBUG
	ComPtr<ID3D12Debug> debugController;
	if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
	{
		debugController->EnableDebugLayer();
	}
	else
	{
		LOG("Failed to enable D3D12 debug layer.");
	}
#endif
};

bool D3D12Module::createFactory()
{
	// Create DXGI factory
	// 0 means no options turned on, DXGI_CREATE_FACTORY_DEBUG means enable debug layer
	UINT flags = 0;

#ifdef _DEBUG
	flags |= DXGI_CREATE_FACTORY_DEBUG;
#endif

	HRESULT hr = CreateDXGIFactory2(flags, IID_PPV_ARGS(&factory));
	if (FAILED(hr))
	{
		LOG("Failed to create DXGI factory: 0x%08X", hr);
		return false;
	}
	return true;
}

bool D3D12Module::selectAdapter()
{
	// Select the first hardware adapter that supports D3D12
	for (UINT adapterIndex = 0;; ++adapterIndex)
	{
		ComPtr<IDXGIAdapter1> currentAdapter;
		if (FAILED(factory->EnumAdapterByGpuPreference(
		        adapterIndex, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&currentAdapter))))
		{
			LOG("No suitable adapter found.");
			return false;
		}
		DXGI_ADAPTER_DESC1 desc;
		currentAdapter->GetDesc1(&desc);
		if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
		{
			continue; // Skip software adapters
		}
		if (SUCCEEDED(D3D12CreateDevice(currentAdapter.Get(), D3D_FEATURE_LEVEL_11_0, _uuidof(ID3D12Device), nullptr)))
		{
			LOG("Selected adapter: %ls", desc.Description);
			adapter = currentAdapter;
			return true;
		}
	}
}

bool D3D12Module::createDevice()
{
	HRESULT hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device));
	if (FAILED(hr))
	{
		LOG("Failed to create D3D12 device: 0x%08X", hr);
		return false;
	}
#ifdef _DEBUG
	ComPtr<ID3D12InfoQueue> infoQueue;
	if (SUCCEEDED(device.As(&infoQueue)))
	{
		LOG("D3D12 Info Queue enabled.");
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
	}
	else
	{
		LOG("Debug layer not available. Info Queue not enabled.");
	}
#endif
	return true;
}

bool D3D12Module::createCommandQueue()
{
	D3D12_COMMAND_QUEUE_DESC desc = {};
	desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

	HRESULT hr = device->CreateCommandQueue(&desc, IID_PPV_ARGS(&commandQueue));
	if (FAILED(hr))
	{
		LOG("Failed to create D3D12 command queue: 0x%08X", hr);
		return false;
	}
	return true;
}

bool D3D12Module::createSwapChain(UINT width, UINT height)
{
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	swapChainDesc.Width = width;
	swapChainDesc.Height = height;
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.Stereo = FALSE;
	swapChainDesc.SampleDesc = {1, 0};
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = FRAMES_IN_FLIGHT;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	swapChainDesc.Flags = 0;

	ComPtr<IDXGISwapChain1> swapChain1;
	HRESULT hr =
	    factory->CreateSwapChainForHwnd(commandQueue.Get(), hwnd, &swapChainDesc, nullptr, nullptr, &swapChain1);
	if (FAILED(hr))
	{
		LOG("Failed to create swap chain: 0x%08X", hr);
		return false;
	}
	hr = swapChain1.As(&swapChain);
	if (FAILED(hr))
	{
		LOG("Failed to query IDXGISwapChain3 interface: 0x%08X", hr);
		return false;
	}
	return true;
}

bool D3D12Module::createRenderTargets()
{
	// Create RTV descriptor heap
	D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
	rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	rtvHeapDesc.NumDescriptors = FRAMES_IN_FLIGHT;
	rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

	HRESULT hr = device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&rtvHeap));
	if (FAILED(hr))
	{
		LOG("Failed to create RTV descriptor heap: 0x%08X", hr);
		return false;
	}

	// Find the size of the RTV descriptor
	rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

	// Create RTVs for each back buffer
	return createRenderTargetViews();
}

bool D3D12Module::createRenderTargetViews()
{
	CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(rtvHeap->GetCPUDescriptorHandleForHeapStart());

	for (UINT i = 0; i < FRAMES_IN_FLIGHT; ++i)
	{
		HRESULT hr = swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i]));
		if (FAILED(hr))
		{
			LOG("Failed to get back buffer %u: 0x%08X", i, hr);
			return false;
		}
		device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, rtvHandle);
		rtvHandle.Offset(1, rtvDescriptorSize);
	}
	return true;
}

bool D3D12Module::createCommandObjects()
{
	for (UINT i = 0; i < FRAMES_IN_FLIGHT; ++i)
	{
		HRESULT hr =
		    device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocators[i]));
		if (FAILED(hr))
		{
			LOG("Failed to create command allocator %u: 0x%08X", i, hr);
			return false;
		}
	}
	HRESULT hr = device->CreateCommandList(
	    0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocators[0].Get(), nullptr, IID_PPV_ARGS(&commandList));
	if (FAILED(hr))
	{
		LOG("Failed to create command list: 0x%08X", hr);
		return false;
	}
	hr = commandList->Close();
	if (FAILED(hr))
	{
		LOG("Failed to close command list: 0x%08X", hr);
		return false;
	}
	return true;
}

bool D3D12Module::createFence()
{
	HRESULT hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
	if (FAILED(hr))
	{
		LOG("Failed to create fence: 0x%08X", hr);
		return false;
	}
	fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	if (fenceEvent == nullptr)
	{
		LOG("Failed to create fence event.");
		return false;
	}
	return true;
}

bool D3D12Module::waitForFence(UINT64 value)
{
	if (fence->GetCompletedValue() >= value)
	{
		return true;
	}

	HRESULT hr = fence->SetEventOnCompletion(value, fenceEvent);
	if (FAILED(hr))
	{
		LOG("Failed to set event on fence completion: 0x%08X", hr);
		return false;
	}
	WaitForSingleObject(fenceEvent, INFINITE);
	return true;
}

bool D3D12Module::flush()
{
	const UINT64 value = ++fenceValue;
	HRESULT hr = commandQueue->Signal(fence.Get(), value);
	if (FAILED(hr))
	{
		LOG("Failed to signal fence: 0x%08X", hr);
		return false;
	}
	return waitForFence(value);
}

void D3D12Module::preRender()
{
	frameIndex = swapChain->GetCurrentBackBufferIndex();

	waitForFence(fenceValues[frameIndex]);

	HRESULT hr = commandAllocators[frameIndex]->Reset();
	if (FAILED(hr))
	{
		LOG("Failed to reset command allocator: 0x%08X", hr);
		return;
	}

	hr = commandList->Reset(commandAllocators[frameIndex].Get(), nullptr);
	if (FAILED(hr))
	{
		LOG("Failed to reset command list: 0x%08X", hr);
		return;
	}

	CD3DX12_RESOURCE_BARRIER toRenderTarget = CD3DX12_RESOURCE_BARRIER::Transition(
	    backBuffers[frameIndex].Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &toRenderTarget);

	const D3D12_CPU_DESCRIPTOR_HANDLE rtv = getRenderTargetDescriptor();
	const D3D12_CPU_DESCRIPTOR_HANDLE dsv = getDepthStencilDescriptor();
	commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);

	const float clearColor[] = {0.1f, 0.2f, 0.4f, 1.0f};
	commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

	const CD3DX12_VIEWPORT viewport(0.0f, 0.0f, static_cast<float>(windowWidth), static_cast<float>(windowHeight));
	const CD3DX12_RECT scissor(0, 0, static_cast<LONG>(windowWidth), static_cast<LONG>(windowHeight));
	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissor);
}

void D3D12Module::postRender()
{
	CD3DX12_RESOURCE_BARRIER toPresent = CD3DX12_RESOURCE_BARRIER::Transition(
	    backBuffers[frameIndex].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &toPresent);

	HRESULT hr = commandList->Close();
	if (FAILED(hr))
	{
		LOG("Failed to close command list: 0x%08X", hr);
		return;
	}

	ID3D12CommandList* lists[] = {commandList.Get()};
	commandQueue->ExecuteCommandLists(_countof(lists), lists);

	hr = swapChain->Present(1, 0);
	if (FAILED(hr))
	{
		LOG("Failed to present swap chain: 0x%08X", hr);
	}

	fenceValues[frameIndex] = ++fenceValue;

	hr = commandQueue->Signal(fence.Get(), fenceValues[frameIndex]);
	if (FAILED(hr))
	{
		LOG("Failed to signal fence: 0x%08X", hr);
	}
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12Module::getRenderTargetDescriptor() const
{
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(rtvHeap->GetCPUDescriptorHandleForHeapStart(), frameIndex, rtvDescriptorSize);
}

void D3D12Module::resize()
{
	if (!swapChain)
	{
		return;
	}

	RECT rect = {};
	GetClientRect(hwnd, &rect);
	UINT width = rect.right - rect.left;
	UINT height = rect.bottom - rect.top;

	DXGI_SWAP_CHAIN_DESC1 desc = {};
	swapChain->GetDesc1(&desc);

	if (width == 0 || height == 0 || (width == desc.Width && height == desc.Height))
	{
		return;
	}

	if (!flush())
	{
		return;
	}

	for (UINT i = 0; i < FRAMES_IN_FLIGHT; ++i)
	{
		backBuffers[i].Reset();
	}

	HRESULT hr = swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
	if (FAILED(hr))
	{
		LOG("Failed to resize swap chain: 0x%08X", hr);
		return;
	}

	windowWidth = width;
	windowHeight = height;

	createRenderTargetViews();
	createDepthStencilBuffer();
}

bool D3D12Module::init()
{
	LOG("D3D12Module::init()");
	RECT rect = {};
	GetClientRect(hwnd, &rect);
	windowWidth = rect.right - rect.left;
	windowHeight = rect.bottom - rect.top;
	LOG("Window size: %ux%u", windowWidth, windowHeight);

	EnableDebugLayer();

	if (!createFactory())
	{
		LOG("Failed to create DXGI factory.");
		return false;
	}
	if (!selectAdapter())
	{
		LOG("Failed to select D3D12 adapter.");
		return false;
	}
	if (!createDevice())
	{
		LOG("Failed to create D3D12 device.");
		return false;
	}
	if (!createCommandQueue())
	{
		LOG("Failed to create D3D12 command queue.");
		return false;
	}
	if (!createSwapChain(windowWidth, windowHeight))
	{
		LOG("Failed to create swap chain.");
		return false;
	}
	if (!createRenderTargets())
	{
		LOG("Failed to create render targets.");
		return false;
	}
	if (!createDepthStencilHeap())
	{
		LOG("Failed to create depth stencil.");
		return false;
	}
	if (!createCommandObjects())
	{
		LOG("Failed to create command objects.");
		return false;
	}
	if (!createFence())
	{
		LOG("Failed to create fence.");
		return false;
	}
	if (!flush())
	{
		LOG("Failed to flush command queue.");
		return false;
	}
	return true;
}

bool D3D12Module::cleanUp()
{
	LOG("D3D12Module::cleanUp()");

	if (commandQueue && fence)
	{
		flush();
	}
	if (fenceEvent)
	{
		CloseHandle(fenceEvent);
		fenceEvent = nullptr;
	}
	fence.Reset();
	commandList.Reset();
	for (UINT i = 0; i < FRAMES_IN_FLIGHT; ++i)
	{
		commandAllocators[i].Reset();
	}
	for (UINT i = 0; i < FRAMES_IN_FLIGHT; ++i)
	{
		backBuffers[i].Reset();
	}
	depthStencilBuffer.Reset();
	dsvHeap.Reset();
	rtvHeap.Reset();
	swapChain.Reset();
	commandQueue.Reset();
	device.Reset();
	adapter.Reset();
	factory.Reset();
	return true;
}

bool D3D12Module::createDepthStencilHeap()
{
	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.NumDescriptors = 1;
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

	HRESULT hr = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&dsvHeap));
	if (FAILED(hr))
	{
		LOG("Failed to create DSV descriptor heap: 0x%08X", hr);
		return false;
	}
	return createDepthStencilBuffer();
}

bool D3D12Module::createDepthStencilBuffer()
{
	CD3DX12_HEAP_PROPERTIES heapProperties(D3D12_HEAP_TYPE_DEFAULT);
	CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(
	    DXGI_FORMAT_D32_FLOAT, windowWidth, windowHeight, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);

	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DXGI_FORMAT_D32_FLOAT;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;

	HRESULT hr = device->CreateCommittedResource(&heapProperties,
	                                             D3D12_HEAP_FLAG_NONE,
	                                             &desc,
	                                             D3D12_RESOURCE_STATE_DEPTH_WRITE,
	                                             &clearValue,
	                                             IID_PPV_ARGS(&depthStencilBuffer));
	if (FAILED(hr))
	{
		LOG("Failed to create depth stencil buffer: 0x%08X", hr);
		return false;
	}

	device->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr, dsvHeap->GetCPUDescriptorHandleForHeapStart());
	return true;
}