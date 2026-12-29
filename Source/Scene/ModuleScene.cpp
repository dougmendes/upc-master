#include "Globals.h"
#include "Scene/ModuleScene.h"
#include "Core/Application.h"
#include "Render/D3D12Module.h"
#include "Render/ModuleResources.h"
#include "ReadData.h"
#include "Render/DebugDrawPass.h"
#include "Render/ModuleShaderDescriptors.h"
#include "Scene/ModuleCamera.h"

namespace
{
struct Vertex
{
	Vector3 position;
	Vector2 uv;
	Vector3 normal;
};
} // namespace

ModuleScene::ModuleScene() = default;
ModuleScene::~ModuleScene() = default;

bool ModuleScene::init()
{
	D3D12Module* d3d12 = app->getD3D12();
	debugDraw = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue());

	return createVertexBuffer() && createTexture() && createRootSignature() && createPipelineState();
}

void ModuleScene::render()
{
	D3D12Module* d3d12 = app->getD3D12();
	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

	const UINT width = d3d12->getWindowWidth();
	const UINT height = d3d12->getWindowHeight();
	const ModuleCamera* camera = app->getCamera();
	const Matrix& view = camera->getView();
	const Matrix& proj = camera->getProjection();
	const Matrix model = Matrix::Identity;
	const Matrix mvp = (model * view * proj).Transpose();

	ModuleShaderDescriptors* shaderDescriptors = app->getShaderDescriptors();
	ModuleSampler* sampler = app->getSampler();
	ID3D12DescriptorHeap* descriptorHeaps[] = {shaderDescriptors->getHeap(), sampler->getHeap()};

	commandList->SetPipelineState(pipelineState.Get());
	commandList->SetGraphicsRootSignature(rootSignature.Get());
	commandList->SetDescriptorHeaps(_countof(descriptorHeaps), descriptorHeaps);
	commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);
	commandList->SetGraphicsRootDescriptorTable(1, shaderDescriptors->getGPUHandle(textureSRV));
	commandList->SetGraphicsRootDescriptorTable(2, sampler->getGPUHandle(settings.samplerType));
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
	commandList->DrawInstanced(vertexCount, 1, 0, 0);

	if (settings.showGrid)
	{
		dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
	}
	if (settings.showAxis)
	{
		dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);
	}
	debugDraw->record(commandList, width, height, view, proj);
}

bool ModuleScene::createVertexBuffer()
{
	const Vertex vertices[] = {{Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f), Vector3(0.0f, 0.0f, 1.0f)},
	                           {Vector3(-1.0f, 1.0f, 0.0f), Vector2(-0.2f, -0.2f), Vector3(0.0f, 0.0f, 1.0f)},
	                           {Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f), Vector3(0.0f, 0.0f, 1.0f)},
	                           {Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f), Vector3(0.0f, 0.0f, 1.0f)},
	                           {Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f), Vector3(0.0f, 0.0f, 1.0f)},
	                           {Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f, 1.2f), Vector3(0.0f, 0.0f, 1.0f)}};

	vertexBuffer = app->getResources()->createDefaultBuffer(vertices, sizeof(vertices));
	if (!vertexBuffer)
	{
		LOG("Failed to create quad vertex buffer.");
		return false;
	}

	vertexCount = _countof(vertices);
	for (const Vertex& vertex : vertices)
	{
		boundingRadius = std::max(boundingRadius, vertex.position.Length());
	}
	vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = sizeof(vertices);
	vertexBufferView.StrideInBytes = sizeof(Vertex);
	return true;
}

bool ModuleScene::createRootSignature()
{
	CD3DX12_DESCRIPTOR_RANGE srvRange;
	srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);

	CD3DX12_DESCRIPTOR_RANGE samplerRange;
	samplerRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0);

	CD3DX12_ROOT_PARAMETER rootParameters[3];
	rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
	rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[2].InitAsDescriptorTable(1, &samplerRange, D3D12_SHADER_VISIBILITY_PIXEL);

	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;
	rootSignatureDesc.Init(_countof(rootParameters),
	                       rootParameters,
	                       0,
	                       nullptr,
	                       D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	ComPtr<ID3DBlob> blob;
	ComPtr<ID3DBlob> errorBlob;
	HRESULT hr = D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errorBlob);
	if (FAILED(hr))
	{
		LOG("Failed to serialize root signature: %s",
		    errorBlob ? static_cast<const char*>(errorBlob->GetBufferPointer()) : "unknown error");
		return false;
	}

	hr = app->getD3D12()->getDevice()->CreateRootSignature(
	    0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature));
	if (FAILED(hr))
	{
		LOG("Failed to create root signature: 0x%08X", hr);
		return false;
	}
	return true;
}

bool ModuleScene::createPipelineState()
{
	const D3D12_INPUT_ELEMENT_DESC inputLayout[] = {{"POSITION",
	                                                 0,
	                                                 DXGI_FORMAT_R32G32B32_FLOAT,
	                                                 0,
	                                                 D3D12_APPEND_ALIGNED_ELEMENT,
	                                                 D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
	                                                 0},
	                                                {"TEXCOORD",
	                                                 0,
	                                                 DXGI_FORMAT_R32G32_FLOAT,
	                                                 0,
	                                                 D3D12_APPEND_ALIGNED_ELEMENT,
	                                                 D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
	                                                 0},
	                                                {"NORMAL",
	                                                 0,
	                                                 DXGI_FORMAT_R32G32B32_FLOAT,
	                                                 0,
	                                                 D3D12_APPEND_ALIGNED_ELEMENT,
	                                                 D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
	                                                 0}};

	const std::vector<uint8_t> vertexShader = DX::ReadData(L"SceneVS.cso");
	const std::vector<uint8_t> pixelShader = DX::ReadData(L"ScenePS.cso");

	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
	psoDesc.pRootSignature = rootSignature.Get();
	psoDesc.VS = {vertexShader.data(), vertexShader.size()};
	psoDesc.PS = {pixelShader.data(), pixelShader.size()};
	psoDesc.InputLayout = {inputLayout, _countof(inputLayout)};
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.NumRenderTargets = 1;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	psoDesc.SampleDesc = {1, 0};
	psoDesc.SampleMask = UINT_MAX;
	psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
	psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

	HRESULT hr = app->getD3D12()->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pipelineState));
	if (FAILED(hr))
	{
		LOG("Failed to create pipeline state: 0x%08X", hr);
		return false;
	}
	return true;
}
bool ModuleScene::createTexture()
{
	texture = app->getResources()->createTextureFromFile(L"Assets/texture.jpg");
	if (!texture)
	{
		return false;
	}

	textureSRV = app->getShaderDescriptors()->createSRV(texture.Get());
	if (textureSRV == ModuleShaderDescriptors::INVALID_INDEX)
	{
		return false;
	}

	LOG("Texture SRV created at descriptor %u", textureSRV);
	return true;
}