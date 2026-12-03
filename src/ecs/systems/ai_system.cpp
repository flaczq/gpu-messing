#include "../../configs/math_config.hpp"
#include "../components/ai_component.hpp"
#include "../components/physics_component.hpp"
#include "../components/transform_component.hpp"
#include "../entites/entity.hpp"
#include "../registry.h"
#include "ai_system.h"

AISystem::AISystem() = default;

void AISystem::fixedUpdate(Registry& registry, float fixedt) {
    for (Entity entity : registry.view<TransformComponent, PhysicsComponent, AIComponent>()) {
        auto* transform = registry.getComponent<TransformComponent>(entity);
        auto* physics = registry.getComponent<PhysicsComponent>(entity);
        auto* ai = registry.getComponent<AIComponent>(entity);

        float stepDelta = ai->speedMultiplier * fixedt;
        ai->distanceTraveled += stepDelta;
        transform->position.z += stepDelta * ai->movingForward;

        if (ai->distanceTraveled > 10.0f) {
            ai->distanceTraveled -= 10.0f;
            ai->movingForward *= -1.0f;
        }
    }
}