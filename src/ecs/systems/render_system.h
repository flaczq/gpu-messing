#pragma once

#include "../../configs/gl_config.hpp"
#include "../../configs/math_config.hpp"
#include "../../graphics/frame_buffer.h"
#include "../../graphics/mesh.h"
#include "../../graphics/shader.h"
#include "../components/camera_component.hpp"
#include "../components/dir_light_movement_component.hpp"
#include "../components/render_component.hpp"
#include "../components/transform_component.hpp"
#include <memory>
#include <vector>

enum class RasterizationMode {
	STANDARD = GL_FILL,
	WIREFRAME = GL_LINE,
	POINTCLOUD = GL_POINT
};
enum class RenderDebugMode {
	NONE,
	AABB,
	LIGHTS
};

// FIXME configuration
struct RenderConfiguration {
	bool postProcessing = false;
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

void framebuffer_size_callback(GLFWwindow* window, int width, int height);

class Registry;

class RenderSystem {
public:
	RenderSystem();

	bool init(int screenWidth, int screenHeight);
	void beginFrame(int width, int height) const;
	void beginFrameMinimap(int minimapWidth, int minimapHeight);
	void update(Registry& registry, float alpha);
	void execute();
	void endFrame(GLFWwindow* window);
	void endFrameMinimap();
	void renderImmediate();
	void toggleRasterizationMode();
	void toggleRenderDebugMode();

private:
	RasterizationMode m_rasterizationMode = RasterizationMode::STANDARD;
	RenderDebugMode m_renderDebugMode = RenderDebugMode::NONE;

	RenderConfiguration m_renderConfiguration{};
	RenderContext m_renderContext{};
	std::vector<RenderCommand> m_opaqueQueue{};
	std::vector<RenderCommand> m_skyboxQueue{};
	std::vector<RenderCommand> m_stencilQueue{};
	std::vector<RenderCommand> m_outlineQueue{};
	std::vector<RenderCommand> m_blendingQueue{};
	std::vector<RenderCommand> m_topLayerQueue{};
	std::vector<RenderCommand> m_uiQueue{};
	std::vector<RenderImmediateCommand> m_renderImmediateCommands{};

	std::unique_ptr<Mesh> m_aabbMesh{};
	std::unique_ptr<Mesh> m_framebufferMesh{};
	std::unique_ptr<Mesh> m_skyboxMesh{};
	std::unique_ptr<FrameBuffer> m_screenFbo{};
	std::shared_ptr<Shader> m_renderImmediateShader{};
	std::shared_ptr<Shader> m_screenTexShader{};
	unsigned int uboMatrices{};

	void m_registerInQueue(RenderQueueType queueType, const RenderCommand& command);
	void m_sortQueueByMaterial(std::vector<RenderCommand>& queue) const;
	void m_sortQueueByDistance(std::vector<RenderCommand>& queue) const;
	void m_renderSortedQueue(const std::vector<RenderCommand>& queue, const std::string& name, const glm::mat4& projection, const glm::mat4& view) const;
};