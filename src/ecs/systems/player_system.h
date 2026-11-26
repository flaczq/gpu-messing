#pragma once

#include "../../configs/math_config.hpp"
#include "../components/player_component.hpp"

class Registry;

class PlayerSystem {
public:
	PlayerSystem();

	void processInput(Registry& registry);
	void fixedUpdate(Registry& registry, float fixedt);

private:
	void m_toggleCrouching(PlayerComponent& player);
	void m_setSprinting(PlayerComponent& player, bool isSprinting);
	void m_toggleGodMode(PlayerComponent& player);
};