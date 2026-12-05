#include "Globals.h"
#include "Scene/ModuleCamera.h"
#include "Core/Application.h"
#include "Render/D3D12Module.h"
#include "Scene/ModuleScene.h"
#include "Keyboard.h"
#include "Mouse.h"

#include <algorithm>
#include <cmath>

bool ModuleCamera::init()
{
	pivotDistance = position.Length();

	const Mouse::State mouse = Mouse::Get().GetState();
	lastMouseX = mouse.x;
	lastMouseY = mouse.y;
	lastScrollValue = mouse.scrollWheelValue;

	updateMatrices();
	return true;
}

void ModuleCamera::update()
{
	const float deltaTime = static_cast<float>(app->getElapsedMilis()) * 0.001f;
	const Mouse::State mouse = Mouse::Get().GetState();
	const Keyboard::State keyboard = Keyboard::Get().GetState();
	const ImGuiIO& io = ImGui::GetIO();

	const float deltaX = static_cast<float>(mouse.x - lastMouseX);
	const float deltaY = static_cast<float>(mouse.y - lastMouseY);
	const int scrollDelta = mouse.scrollWheelValue - lastScrollValue;
	lastMouseX = mouse.x;
	lastMouseY = mouse.y;
	lastScrollValue = mouse.scrollWheelValue;

	const float speedMultiplier = (keyboard.LeftShift || keyboard.RightShift) ? 2.0f : 1.0f;

	if (!io.WantCaptureMouse)
	{
		if (mouse.rightButton)
		{
			rotate(deltaX, deltaY);

			const Vector3 forward = getForward();
			Vector3 right = forward.Cross(Vector3::Up);
			right.Normalize();

			Vector3 direction = Vector3::Zero;
			if (keyboard.W) direction += forward;
			if (keyboard.S) direction -= forward;
			if (keyboard.D) direction += right;
			if (keyboard.A) direction -= right;

			if (direction != Vector3::Zero)
			{
				direction.Normalize();
				position += direction * MOVE_SPEED * speedMultiplier * deltaTime;
			}
		}
		else if (keyboard.LeftAlt && mouse.leftButton)
		{
			orbit(deltaX, deltaY);
		}

		if (scrollDelta != 0)
		{
			zoom(static_cast<float>(scrollDelta) / WHEEL_DELTA * speedMultiplier);
		}
	}

	const bool focusKeyDown = keyboard.F;
	if (focusKeyDown && !focusKeyWasDown && !io.WantCaptureKeyboard)
	{
		const ModuleScene* scene = app->getScene();
		focus(scene->getBoundingCenter(), scene->getBoundingRadius());
	}
	focusKeyWasDown = focusKeyDown;

	updateMatrices();
}

void ModuleCamera::focus(const Vector3& center, float radius)
{
	pivotDistance = radius / std::sin(FIELD_OF_VIEW * 0.5f);
	position = center - getForward() * pivotDistance;
}

Vector3 ModuleCamera::getForward() const
{
	const float cosPitch = std::cos(pitch);
	return Vector3(std::sin(yaw) * cosPitch, std::sin(pitch), -std::cos(yaw) * cosPitch);
}

void ModuleCamera::rotate(float deltaX, float deltaY)
{
	yaw += deltaX * ROTATION_SPEED;
	pitch = std::clamp(pitch - deltaY * ROTATION_SPEED, -MAX_PITCH, MAX_PITCH);
}

void ModuleCamera::orbit(float deltaX, float deltaY)
{
	const Vector3 pivot = position + getForward() * pivotDistance;
	rotate(deltaX, deltaY);
	position = pivot - getForward() * pivotDistance;
}

void ModuleCamera::zoom(float amount)
{
	const float step = std::min(amount * ZOOM_STEP, pivotDistance - MIN_PIVOT_DISTANCE);
	position += getForward() * step;
	pivotDistance -= step;
}

void ModuleCamera::updateMatrices()
{
	view = Matrix::CreateLookAt(position, position + getForward(), Vector3::Up);

	const D3D12Module* d3d12 = app->getD3D12();
	const float aspect = static_cast<float>(d3d12->getWindowWidth()) / static_cast<float>(d3d12->getWindowHeight());
	projection = Matrix::CreatePerspectiveFieldOfView(FIELD_OF_VIEW, aspect, NEAR_PLANE, FAR_PLANE);
}