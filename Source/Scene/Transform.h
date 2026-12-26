#pragma once
#include "Globals.h"

struct Transform
{
	Vector3 position = Vector3::Zero;
	Vector3 rotation = Vector3::Zero; // Euler angles, in degrees
	Vector3 scale = Vector3::One;

	// Rotation order X, Y, Z: must match ImGuizmo
	Matrix getMatrix() const
	{
		return Matrix::CreateScale(scale) * Matrix::CreateRotationX(XMConvertToRadians(rotation.x)) *
		       Matrix::CreateRotationY(XMConvertToRadians(rotation.y)) *
		       Matrix::CreateRotationZ(XMConvertToRadians(rotation.z)) * Matrix::CreateTranslation(position);
	}
};