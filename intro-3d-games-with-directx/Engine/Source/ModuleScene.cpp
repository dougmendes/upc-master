#include "Globals.h"
#include "ModuleScene.h"
#include "Application.h"
#include "D3D12Module.h"

void ModuleScene::render()
{
	D3D12Module* d3d12 = app->getD3D12();
	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
	ID3D12Resource* backBuffer = d3d12->getBackBuffer();

	HRESULT hr = commandList->Reset(d3d12->getCommandAllocator(), nullptr);
	if (FAILED(hr))
	{
		LOG("Failed to reset command list: 0x%08X", hr);
		return;
	}

	CD3DX12_RESOURCE_BARRIER toRenderTarget = CD3DX12_RESOURCE_BARRIER::Transition(
		backBuffer,
		D3D12_RESOURCE_STATE_PRESENT,
		D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &toRenderTarget);

	const float clearColor[] = { 0.1f, 0.2f, 0.4f, 1.0f };
	commandList->ClearRenderTargetView(d3d12->getRenderTargetDescriptor(), clearColor, 0, nullptr);

	CD3DX12_RESOURCE_BARRIER toPresent = CD3DX12_RESOURCE_BARRIER::Transition(
		backBuffer,
		D3D12_RESOURCE_STATE_RENDER_TARGET,
		D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &toPresent);

	hr = commandList->Close();
	if (FAILED(hr))
	{
		LOG("Failed to close command list: 0x%08X", hr);
		return;
	}

	ID3D12CommandList* lists[] = { commandList };
	d3d12->getCommandQueue()->ExecuteCommandLists(_countof(lists), lists);
}