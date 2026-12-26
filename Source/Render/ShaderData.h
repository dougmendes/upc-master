#pragma once
#include "Globals.h"

// Mirrors the cbuffers in Source/Shaders. Keep the same member order.
namespace ShaderData
{
struct PerFrame // register b2
{
	Vector3 lightDirection = Vector3::UnitX;
	float pad0 = 0.0f;
	Vector3 lightColour = Vector3::One;
	float pad1 = 0.0f;
	Vector3 ambientColour = Vector3::Zero;
	float pad2 = 0.0f;
	Vector3 viewPos = Vector3::Zero;
	float pad3 = 0.0f;
};
static_assert(sizeof(PerFrame) == 64, "PerFrame must match the HLSL cbuffer");

struct MaterialData
{
	Vector4 diffuseColour = Vector4::One;
	Vector3 specularColour = Vector3(0.04f);
	float shininess = 32.0f;
	BOOL hasDiffuseTex = FALSE;
	float pad[3] = {};
};
static_assert(sizeof(MaterialData) == 48, "MaterialData must match the HLSL struct");

struct PerInstance // register b1
{
	Matrix modelMat;  // transposed on upload
	Matrix normalMat; // transposed on upload
	MaterialData material;
};
static_assert(sizeof(PerInstance) == 176, "PerInstance must match the HLSL cbuffer");
} // namespace ShaderData