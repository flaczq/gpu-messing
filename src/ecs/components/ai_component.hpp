#pragma once

#include "i_component.hpp"

struct AIComponent : public IComponent {
	float speedMultiplier	= 2.0f;
	float movingForward		= 1.0f;
	float distanceTraveled	= 0.0f;

	//AIComponent() = default;
	AIComponent() {}
};