#pragma once
#include "Globals.h"

struct LightSettings
{
	Vector3 direction = Vector3::UnitX; // from the light to the surface
	Vector3 colour = Vector3::One;
	Vector3 ambientColour = Vector3::Zero;
};