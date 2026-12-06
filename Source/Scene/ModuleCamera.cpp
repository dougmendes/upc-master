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
	target = center;
	const float distance = radius / std::sin(FIELD_OF_VIEW * 0.5f);
	position = target - getForward() * distance;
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
	const float distance = Vector3::Distance(position, target);
	lookAt(target);
	rotate(deltaX, deltaY);
	position = target - getForward() * distance;
}

void ModuleCamera::zoom(float amount)
{
	const Vector3 forward = getForward();
	float step = amount * ZOOM_STEP;

	const float distanceAhead = (target - position).Dot(forward);
	if (distanceAhead > 0.0f)
	{
		step = std::min(step, std::max(distanceAhead - MIN_TARGET_DISTANCE, 0.0f));
	}
	position += forward * step;
}

void ModuleCamera::updateMatrices()
{
	view = Matrix::CreateLookAt(position, position + getForward(), Vector3::Up);

	const D3D12Module* d3d12 = app->getD3D12();
	const float aspect = static_cast<float>(d3d12->getWindowWidth()) / static_cast<float>(d3d12->getWindowHeight());
	projection = Matrix::CreatePerspectiveFieldOfView(FIELD_OF_VIEW, aspect, NEAR_PLANE, FAR_PLANE);
}

void ModuleCamera::lookAt(const Vector3& point)
{
	Vector3 direction = point - position;
	direction.Normalize();
	yaw = std::atan2(direction.x, -direction.z);
	pitch = std::clamp(std::asin(direction.y), -MAX_PITCH, MAX_PITCH);
}