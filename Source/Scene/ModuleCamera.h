#pragma once
#include "Core/Module.h"

class ModuleCamera : public Module
{
public:
	bool init() override;
	void update() override;

	const Matrix& getView() const { return view; }
	const Matrix& getProjection() const { return projection; }

	void focus(const Vector3& center, float radius);

private:
	Vector3 getForward() const;
	void rotate(float deltaX, float deltaY);
	void orbit(float deltaX, float deltaY);
	void zoom(float amount);
	void updateMatrices();
	void lookAt(const Vector3& point);

	static constexpr float FIELD_OF_VIEW = XM_PIDIV4;
	static constexpr float NEAR_PLANE = 0.1f;
	static constexpr float FAR_PLANE = 1000.0f;
	static constexpr float MOVE_SPEED = 5.0f;       // units per second
	static constexpr float ROTATION_SPEED = 0.005f; // radians per pixel
	static constexpr float ZOOM_STEP = 1.0f;        // units per wheel notch
	static constexpr float MIN_TARGET_DISTANCE = 0.5f;
	static constexpr float MAX_PITCH = 1.55f; // just under 90 degrees

	Vector3 position = Vector3(0.0f, 10.0f, 10.0f);
	Vector3 target = Vector3::Zero;

	float yaw = 0.0f;
	float pitch = -XM_PIDIV4;

	int lastMouseX = 0;
	int lastMouseY = 0;
	int lastScrollValue = 0;
	bool focusKeyWasDown = false;

	Matrix view;
	Matrix projection;
};