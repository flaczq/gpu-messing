#pragma once

#include "../components/camera_component.hpp"
#include "../components/transform_component.hpp"

class Registry;

class CameraSystem {
public:
	CameraSystem();

	void processInput(Registry& registry);
	//void updateView(Registry& registry, float alpha);
	//void updateProjection(Registry& registry);
	void updateAspect(Registry& registry, int width, int height);
	void logPosition(Registry& registry);

private:
	void m_processMouseScroll(CameraComponent& camera, float yOffset);
	void m_processMouseMovement(TransformComponent& transform, CameraComponent& camera, float xOffset, float yOffset, bool clampPitch = true);
};