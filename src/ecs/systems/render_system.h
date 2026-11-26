#pragma once

#include "../../api/i_renderer.h"
#include "../../configs/math_config.hpp"
#include "../components/camera_component.hpp"
#include "../components/dir_light_movement_component.hpp"
#include "../components/render_component.hpp"
#include "../components/transform_component.hpp"
#include <memory>
#include <vector>

enum class RenderDebugMode {
	NONE,
	AABB,
	LIGHTS
};

struct RenderContext {
	glm::mat4 cameraView{};
	glm::mat4 noTranslationCameraView{};
	glm::mat4 cameraProjection{};
	float cameraAspect{};
	glm::vec3 cameraPosition{};
	glm::vec3 cameraFlatFront{};
	bool hasDirLightMovement{};
	glm::vec3 dirLightMovementDirection{};
	glm::vec3 dirLightMovementColor{};
};
struct RenderCommand {
	Model* model{};
	Material* material{};
	glm::mat4 modelMatrix{};
	glm::mat3 normalMatrix{};
	glm::vec3 position{};
};
struct RenderImmediateCommand {
	glm::vec3 position{};
	glm::quat rotation{};
	glm::vec3 scale{};
	glm::vec3 size{};
	glm::vec3 center{};
	glm::vec3 color{};
};

class Registry;

class RenderSystem {
public:
	RenderSystem(std::unique_ptr<IRenderer> renderer);
	~RenderSystem();

	bool init(int screenWidth, int screenHeight);
	void beginFrame(int width, int height) const;
	void beginFrameMinimap(int minimapWidth, int minimapHeight);
	void update(Registry& registry, float alpha);
	void execute();
	void endFrame();
	void endFrameMinimap();
	void renderImmediate();
	void toggleRasterizationMode();
	void toggleRenderDebugMode();

private:
	std::unique_ptr<IRenderer> m_renderer{};

	RenderContext m_renderContext{};
	std::vector<RenderCommand> m_opaqueQueue{};
	std::vector<RenderCommand> m_stencilQueue{};
	std::vector<RenderCommand> m_outlineQueue{};
	std::vector<RenderCommand> m_blendingQueue{};
	std::vector<RenderCommand> m_singlesQueue{};
	std::vector<RenderCommand> m_topLayerQueue{};
	std::vector<RenderCommand> m_uiQueue{};
	std::vector<RenderImmediateCommand> m_renderImmediateCommands{};

	RenderDebugMode m_renderDebugMode = RenderDebugMode::NONE;

	void m_registerInQueue(RenderQueueType queueType, const RenderCommand& command);
	void m_sortQueueByMaterial(std::vector<RenderCommand>& queue) const;
	void m_sortQueueByDistance(std::vector<RenderCommand>& queue) const;
	void m_renderSortedQueue(const std::vector<RenderCommand>& queue, const std::string& name, const glm::mat4& projection, const glm::mat4& view) const;
};