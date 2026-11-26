#pragma once

#include "../../configs/math_config.hpp"
#include "../components/identity_component.hpp"
#include "../components/physics_component.hpp"
#include "../components/player_component.hpp"
#include "../components/transform_component.hpp"
#include <vector>

struct PhysicsCommand {
	IdentityComponent& identity;
	TransformComponent& transform;
	PhysicsComponent& physics;
	PlayerComponent* optionalPlayer;
};

class Registry;

class PhysicsSystem {
public:
	PhysicsSystem();

	bool init();
	void fixedUpdate(Registry& registry, float fixedt);
	void execute();

private:
	std::vector<PhysicsCommand> m_physicsQueue{};

	void m_registerInQueue(const PhysicsCommand& command);
	void m_updateAABB(AABB& aabb, const glm::vec3& position, const glm::quat& rotation, const glm::vec3& scale);
	glm::vec3 m_findMinimumTranslationVector(const AABB& aabbA, const AABB& aabbB);
	void m_resolveCollisionWithMTV(PhysicsCommand& commandA, PhysicsCommand& commandB, const glm::vec3& mtv);
};