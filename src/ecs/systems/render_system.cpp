#include "../../api/i_backend.h"
#include "../../api/i_renderer.h"
#include "../../configs/log_config.hpp"
#include "../../graphics/material.h"
#include "../../graphics/shader.h"
#include "../../managers/resource_manager.h"
#include "../../utils/color_constants.hpp"
#include "../../utils/enum_utils.hpp"
#include "../../utils/math_utils.hpp"
#include "../components/camera_component.hpp"
#include "../components/dir_light_movement_component.hpp"
#include "../components/physics_component.hpp"
#include "../components/player_component.hpp"
#include "../components/render_component.hpp"
#include "../components/transform_component.hpp"
#include "../entites/entity.hpp"
#include "../registry.h"
#include "../systems/camera_system.h"
#include "render_system.h"
#include <algorithm>
#include <memory>

RenderSystem::RenderSystem(std::unique_ptr<IRenderer> renderer)
    : m_renderer(std::move(renderer))
{
}

RenderSystem::~RenderSystem() = default;

bool RenderSystem::init(int screenWidth, int screenHeight) {
    // FIXME hardcoded max: 100
    m_opaqueQueue.reserve(100);
    m_stencilQueue.reserve(100);
    m_outlineQueue.reserve(100);
    m_blendingQueue.reserve(100);
    m_singlesQueue.reserve(100);
    m_topLayerQueue.reserve(100);
    m_uiQueue.reserve(100);

    m_renderer->init(screenWidth, screenHeight);

    return true;
}

void RenderSystem::beginFrame(int width, int height) const {
    m_renderer->beginFrame(0, 0, width, height);
}

void RenderSystem::beginFrameMinimap(int minimapWidth, int minimapHeight) {
    m_renderer->beginFrameMinimap(minimapWidth * 3, minimapHeight * 3, minimapWidth, minimapHeight);
}

void RenderSystem::update(Registry& registry, float alpha) {
    m_renderContext = RenderContext{};
    // CAMERA+PLAYER
    for (Entity entity : registry.view<TransformComponent, CameraComponent>()) {
        auto* transform = registry.getComponent<TransformComponent>(entity);
        auto* camera = registry.getComponent<CameraComponent>(entity);
        auto* optionalPlayer = registry.getComponent<PlayerComponent>(entity);

        // find primary camera for RenderContext
        if (camera->isPrimary) {
            float yOffset = 0.0f;
            // FIXME make it more abstract because Camera can follow non-Player entity
            if (optionalPlayer != nullptr) {
                yOffset = optionalPlayer->isCrouching ? Constants::Stats::Camera::CROUCHING_OFFSET : Constants::Stats::Camera::STANDING_OFFSET;
            }
            // view and projection for most passes
            m_renderContext.cameraView = Utils::Math::calculateView(transform->position,
                                                                    transform->prevPosition,
                                                                    camera->yaw,
                                                                    camera->pitch,
                                                                    alpha,
                                                                    yOffset);
            m_renderContext.noTranslationCameraView = glm::mat4(glm::mat3(m_renderContext.cameraView));
            m_renderContext.cameraProjection = Utils::Math::calculateProjection(
                camera->fov,
                camera->aspect,
                camera->nearPlane,
                camera->farPlane
            );
            m_renderContext.cameraAspect = camera->aspect;
            m_renderContext.cameraPosition = transform->position;
            m_renderContext.cameraFlatFront = Utils::Math::calculateFlatFront(camera->yaw);
            // TODO only primary Camera for now
            break;
        }
    }
    // DIR_LIGHT_MOVEMENT
    for (Entity entity : registry.view<DirLightMovementComponent>()) {
        auto* dirLightMovement = registry.getComponent<DirLightMovementComponent>(entity);

        if (dirLightMovement->isPrimary) {
            m_renderContext.hasDirLightMovement = true;
            m_renderContext.dirLightMovementDirection = dirLightMovement->direction;
            m_renderContext.dirLightMovementColor = dirLightMovement->color;
            // TODO only primary Directional Light for now
            break;
        }
    }

    // RENDER IMMEDIATE
    switch (m_renderDebugMode) {
        case RenderDebugMode::NONE:
            break;
        case RenderDebugMode::AABB:
            for (Entity entity : registry.view<TransformComponent, PhysicsComponent>()) {
                auto* transform = registry.getComponent<TransformComponent>(entity);
                auto* physics = registry.getComponent<PhysicsComponent>(entity);

                glm::vec3 aabbSize = Utils::Math::calculateSize(physics->AABB.worldMin, physics->AABB.worldMax);
                glm::vec3 aabbCenter = Utils::Math::calculateCenter(physics->AABB.worldMin, physics->AABB.worldMax);
                glm::vec3 aabbColor = physics->isColliding ? Constants::Color::RED : Constants::Color::GREEN;
                RenderImmediateCommand command = {
                        transform->position,
                        transform->rotation,
                        transform->scale,
                        aabbSize,
                        aabbCenter,
                        aabbColor
                };
                m_renderImmediateCommands.push_back(command);
            }
            break;
        case RenderDebugMode::LIGHTS:
            for (Entity entity : registry.view<TransformComponent, DirLightMovementComponent>()) {
                auto* transform = registry.getComponent<TransformComponent>(entity);
                auto* dirLightMovement = registry.getComponent<DirLightMovementComponent>(entity);

                RenderImmediateCommand command = {
                        transform->position,
                        transform->rotation,
                        transform->scale,
                        glm::vec3(0.4f),
                        transform->position,
                        Constants::Color::PURPLE
                };
                m_renderImmediateCommands.push_back(command);
            }
            break;
    }

    // RENDER
    for (Entity entity : registry.view<TransformComponent, RenderComponent>()) {
        auto* transform = registry.getComponent<TransformComponent>(entity);
        auto* render = registry.getComponent<RenderComponent>(entity);

        glm::mat4 modelMatrix = Utils::Math::calculateInterpolatedModelMatrix(transform->position,
                                                                              transform->prevPosition,
                                                                              transform->rotation,
                                                                              transform->prevRotation,
                                                                              transform->scale,
                                                                              transform->prevScale,
                                                                              alpha);
        glm::mat3 normalMatrix = Utils::Math::calculateNormalMatrix(modelMatrix);
        glm::vec3 interPosition = Utils::Math::calculateInterpolatedPosition(transform->position,
                                                                             transform->prevPosition,
                                                                             alpha);
        RenderQueueType queueType = render->queueType;
        RenderCommand command = {
            render->model.get(),
            render->material.get(),
            modelMatrix,
            normalMatrix,
            interPosition
        };
        m_registerInQueue(queueType, command);
    }
}

void RenderSystem::m_registerInQueue(RenderQueueType queueType, const RenderCommand& command) {
    //       ▄████████    ▄████████ ███▄▄▄▄   ████████▄     ▄████████    ▄████████      
    //      ███    ███   ███    ███ ███▀▀▀██▄ ███   ▀███   ███    ███   ███    ███      
    //      ███    ███   ███    █▀  ███   ███ ███    ███   ███    █▀    ███    ███      
    //     ▄███▄▄▄▄██▀  ▄███▄▄▄     ███   ███ ███    ███  ▄███▄▄▄      ▄███▄▄▄▄██▀      
    //    ▀▀███▀▀▀▀▀   ▀▀███▀▀▀     ███   ███ ███    ███ ▀▀███▀▀▀     ▀▀███▀▀▀▀▀        
    //    ▀███████████   ███    █▄  ███   ███ ███    ███   ███    █▄  ▀███████████      
    //      ███    ███   ███    ███ ███   ███ ███   ▄███   ███    ███   ███    ███      
    //      ███    ███   ██████████  ▀█   █▀  ████████▀    ██████████   ███    ███      
    //      ███    ███                                                  ███    ███      
    // 
    //       ▄███████▄    ▄████████    ▄████████    ▄████████    ▄████████    ▄████████ 
    //      ███    ███   ███    ███   ███    ███   ███    ███   ███    ███   ███    ███ 
    //      ███    ███   ███    ███   ███    █▀    ███    █▀    ███    █▀    ███    █▀  
    //      ███    ███   ███    ███   ███          ███         ▄███▄▄▄       ███        
    //    ▀█████████▀  ▀███████████ ▀███████████ ▀███████████ ▀▀███▀▀▀     ▀███████████ 
    //      ███          ███    ███          ███          ███   ███    █▄           ███ 
    //      ███          ███    ███    ▄█    ███    ▄█    ███   ███    ███    ▄█    ███ 
    //     ▄████▀        ███    █▀   ▄████████▀   ▄████████▀    ██████████  ▄████████▀  
    switch (queueType) {
        case RenderQueueType::OPAQUE:
            m_opaqueQueue.push_back(command);
            break;
        case RenderQueueType::STENCIL:
            m_stencilQueue.push_back(command);
            break;
        case RenderQueueType::OUTLINE:
            m_outlineQueue.push_back(command);
            break;
        case RenderQueueType::BLENDING:
            m_blendingQueue.push_back(command);
            break;
        case RenderQueueType::SINGLES:
            m_singlesQueue.push_back(command);
            break;
        case RenderQueueType::TOP_LAYER:
            m_topLayerQueue.push_back(command);
            break;
        case RenderQueueType::UI:
            m_uiQueue.push_back(command);
            break;
    }
}

// ORDER: opaque -> transparent back-to-front
void RenderSystem::execute() {
    m_renderer->render(RenderState::BEFORE);

    //     ▄██████▄     ▄███████▄    ▄████████ ████████▄   ███    █▄     ▄████████ 
    //    ███    ███   ███    ███   ███    ███ ███    ███  ███    ███   ███    ███ 
    //    ███    ███   ███    ███   ███    ███ ███    ███  ███    ███   ███    █▀  
    //    ███    ███   ███    ███   ███    ███ ███    ███  ███    ███  ▄███▄▄▄     
    //    ███    ███ ▀█████████▀  ▀███████████ ███    ███  ███    ███ ▀▀███▀▀▀     
    //    ███    ███   ███          ███    ███ ███    ███  ███    ███   ███    █▄  
    //    ███    ███   ███          ███    ███ ███  ▀ ███  ███    ███   ███    ███ 
    //     ▀██████▀   ▄████▀        ███    █▀   ▀██████▀▄█ ████████▀    ██████████ 
    if (!m_opaqueQueue.empty()) {
        m_sortQueueByMaterial(m_opaqueQueue);
        m_renderSortedQueue(m_opaqueQueue, "opaque pass", m_renderContext.cameraProjection, m_renderContext.cameraView);
    }

    //       ▄████████     ███        ▄████████ ███▄▄▄▄    ▄████████  ▄█   ▄█       
    //      ███    ███ ▀█████████▄   ███    ███ ███▀▀▀██▄ ███    ███ ███  ███       
    //      ███    █▀     ▀███▀▀██   ███    █▀  ███   ███ ███    █▀  ███▌ ███       
    //      ███            ███   ▀  ▄███▄▄▄     ███   ███ ███        ███▌ ███       
    //    ▀███████████     ███     ▀▀███▀▀▀     ███   ███ ███        ███▌ ███       
    //             ███     ███       ███    █▄  ███   ███ ███    █▄  ███  ███       
    //       ▄█    ███     ███       ███    ███ ███   ███ ███    ███ ███  ███▌    ▄ 
    //     ▄████████▀     ▄████▀     ██████████  ▀█   █▀  ████████▀  █▀   █████▄▄██ 
    //                                                                    ▀         
    if (!m_stencilQueue.empty()) {
        m_renderer->stencilPass();
        m_sortQueueByMaterial(m_stencilQueue);
        m_renderSortedQueue(m_stencilQueue, "stencil pass", m_renderContext.cameraProjection, m_renderContext.cameraView);
    }

    //     ▄██████▄  ███    █▄      ███      ▄█        ▄█  ███▄▄▄▄      ▄████████ 
    //    ███    ███ ███    ███ ▀█████████▄ ███       ███  ███▀▀▀██▄   ███    ███ 
    //    ███    ███ ███    ███    ▀███▀▀██ ███       ███▌ ███   ███   ███    █▀  
    //    ███    ███ ███    ███     ███   ▀ ███       ███▌ ███   ███  ▄███▄▄▄     
    //    ███    ███ ███    ███     ███     ███       ███▌ ███   ███ ▀▀███▀▀▀     
    //    ███    ███ ███    ███     ███     ███       ███  ███   ███   ███    █▄  
    //    ███    ███ ███    ███     ███     ███▌    ▄ ███  ███   ███   ███    ███ 
    //     ▀██████▀  ████████▀     ▄████▀   █████▄▄██ █▀    ▀█   █▀    ██████████ 
    //                                      ▀                                     
    if (!m_outlineQueue.empty()) {
        m_renderer->outlinePass(RenderState::BEFORE);
        m_sortQueueByMaterial(m_outlineQueue);
        m_renderSortedQueue(m_outlineQueue, "outline pass", m_renderContext.cameraProjection, m_renderContext.cameraView);
        m_renderer->outlinePass(RenderState::AFTER);
    }

    //    ▀█████████▄   ▄█          ▄████████ ███▄▄▄▄   ████████▄   ▄█  ███▄▄▄▄      ▄██████▄  
    //      ███    ███ ███         ███    ███ ███▀▀▀██▄ ███   ▀███ ███  ███▀▀▀██▄   ███    ███ 
    //      ███    ███ ███         ███    █▀  ███   ███ ███    ███ ███▌ ███   ███   ███    █▀  
    //     ▄███▄▄▄██▀  ███        ▄███▄▄▄     ███   ███ ███    ███ ███▌ ███   ███  ▄███        
    //    ▀▀███▀▀▀██▄  ███       ▀▀███▀▀▀     ███   ███ ███    ███ ███▌ ███   ███ ▀▀███ ████▄  
    //      ███    ██▄ ███         ███    █▄  ███   ███ ███    ███ ███  ███   ███   ███    ███ 
    //      ███    ███ ███▌    ▄   ███    ███ ███   ███ ███   ▄███ ███  ███   ███   ███    ███ 
    //    ▄█████████▀  █████▄▄██   ██████████  ▀█   █▀  ████████▀  █▀    ▀█   █▀    ████████▀  
    //                 ▀                                                                       
    if (!m_blendingQueue.empty()) {
        m_renderer->blendingPass(RenderState::BEFORE);
        m_sortQueueByDistance(m_blendingQueue);
        m_renderSortedQueue(m_blendingQueue, "blending pass", m_renderContext.cameraProjection, m_renderContext.cameraView);
        m_renderer->blendingPass(RenderState::AFTER);
    }

    //       ▄████████  ▄█  ███▄▄▄▄      ▄██████▄   ▄█          ▄████████    ▄████████ 
    //      ███    ███ ███  ███▀▀▀██▄   ███    ███ ███         ███    ███   ███    ███ 
    //      ███    █▀  ███▌ ███   ███   ███    █▀  ███         ███    █▀    ███    █▀  
    //      ███        ███▌ ███   ███  ▄███        ███        ▄███▄▄▄       ███        
    //    ▀███████████ ███▌ ███   ███ ▀▀███ ████▄  ███       ▀▀███▀▀▀     ▀███████████ 
    //             ███ ███  ███   ███   ███    ███ ███         ███    █▄           ███ 
    //       ▄█    ███ ███  ███   ███   ███    ███ ███▌    ▄   ███    ███    ▄█    ███ 
    //     ▄████████▀  █▀    ▀█   █▀    ████████▀  █████▄▄██   ██████████  ▄████████▀  
    //                                             ▀                                   
    if (!m_singlesQueue.empty()) {
        // single models: skybox, ...
        m_renderer->singlesPass(RenderState::BEFORE);
        m_sortQueueByMaterial(m_singlesQueue);
        m_renderSortedQueue(m_singlesQueue, "singles pass", m_renderContext.cameraProjection, m_renderContext.noTranslationCameraView);
        m_renderer->singlesPass(RenderState::AFTER);
    }

    //        ███      ▄██████▄     ▄███████▄                        
    //    ▀█████████▄ ███    ███   ███    ███                        
    //       ▀███▀▀██ ███    ███   ███    ███                        
    //        ███   ▀ ███    ███   ███    ███                        
    //        ███     ███    ███ ▀█████████▀                         
    //        ███     ███    ███   ███                               
    //        ███     ███    ███   ███                               
    //       ▄████▀    ▀██████▀   ▄████▀                             
    //                                                               
    //     ▄█          ▄████████ ▄██   ▄      ▄████████    ▄████████ 
    //    ███         ███    ███ ███   ██▄   ███    ███   ███    ███ 
    //    ███         ███    ███ ███▄▄▄███   ███    █▀    ███    ███ 
    //    ███         ███    ███ ▀▀▀▀▀▀███  ▄███▄▄▄      ▄███▄▄▄▄██▀ 
    //    ███       ▀███████████ ▄██   ███ ▀▀███▀▀▀     ▀▀███▀▀▀▀▀   
    //    ███         ███    ███ ███   ███   ███    █▄  ▀███████████ 
    //    ███▌    ▄   ███    ███ ███   ███   ███    ███   ███    ███ 
    //    █████▄▄██   ███    █▀   ▀█████▀    ██████████   ███    ███ 
    //    ▀                                               ███    ███ 
    if (!m_topLayerQueue.empty()) {
        // always last (before UI)
        m_renderer->topLayerPass();
        glm::mat4 topLayerProjection = Utils::Math::calculateProjection(
            45.0f,
            m_renderContext.cameraAspect,
            0.01f,
            10.0f
        );
        m_sortQueueByMaterial(m_topLayerQueue);
        m_renderSortedQueue(m_topLayerQueue, "top layer pass", topLayerProjection, m_renderContext.cameraView);
    }

    //    ███    █▄   ▄█  
    //    ███    ███ ███  
    //    ███    ███ ███▌ 
    //    ███    ███ ███▌ 
    //    ███    ███ ███▌ 
    //    ███    ███ ███  
    //    ███    ███ ███  
    //    ████████▀  █▀   
    //                    
    if (!m_uiQueue.empty()) {
        // always last (last last)
        m_sortQueueByMaterial(m_uiQueue);
        m_renderSortedQueue(m_uiQueue, "ui pass", m_renderContext.cameraProjection, m_renderContext.cameraView);
    }

    m_renderer->render(RenderState::AFTER);

    m_opaqueQueue.clear();
    m_stencilQueue.clear();
    m_outlineQueue.clear();
    m_blendingQueue.clear();
    m_singlesQueue.clear();
    m_topLayerQueue.clear();
    m_uiQueue.clear();
}

void RenderSystem::m_sortQueueByMaterial(std::vector<RenderCommand>& queue) const {
    if (queue.size() < 2) {
        return;
    }

    // sort by material address
    std::sort(queue.begin(), queue.end(), [](const RenderCommand& cmd1, const RenderCommand& cmd2) {
        return cmd1.material < cmd2.material;
    });
}

void RenderSystem::m_sortQueueByDistance(std::vector<RenderCommand>& queue) const {
    if (queue.size() < 2) {
        return;
    }

    // sort by the distance to the main camera (furthest to closest)
    glm::vec3 cameraPosition = m_renderContext.cameraPosition;
    glm::vec3 cameraFlatFront = m_renderContext.cameraFlatFront;
    std::sort(queue.begin(), queue.end(), [cameraPosition, cameraFlatFront](const RenderCommand& cmdA, const RenderCommand& cmdB) {
        return glm::dot(cmdB.position - cameraPosition, cameraFlatFront) < glm::dot(cmdA.position - cameraPosition, cameraFlatFront);
    });
}

// TODO: use UBO
void RenderSystem::m_renderSortedQueue(const std::vector<RenderCommand>& queue, const std::string& name, const glm::mat4& projection, const glm::mat4& view) const {
    if (queue.empty()) {
        //LOG_D("Empty queue for: " << name << " - nothing to render");
        return;
    } else {
        //LOG_D("--- " << name);
    }

    // shader sorting
    Material* lastMaterial = nullptr;
    Shader* lastShader = nullptr;
    for (auto& cmd : queue) {
        Material* currMaterial = cmd.material;
        if (currMaterial != lastMaterial) {
            //const std::string& lastMN = (lastMaterial != nullptr) ? lastMaterial->getName() : "NULL";
            //LOG_D("Switching material from: " << lastMN << " to: " << currMaterial->getName());
            Shader* currShader = currMaterial->getShader();
            if (currShader != lastShader) {
                //unsigned int lastSI = (lastShader != nullptr) ? lastShader->getID() : 999;
                //LOG_D("Switching shader from: " << lastSI << " to: " << currShader->getID());
                currShader->use();

                // draws per-shader (rarely)
                currShader->setMat4fv("view", view);
                currShader->setMat4fv("projection", projection);
                currShader->setVec3fv("cameraPos", m_renderContext.cameraPosition);
                currShader->setVec3fv("viewPos", cmd.position);
                if (m_renderContext.hasDirLightMovement) {
                    currShader->setVec3fv("lightDir", m_renderContext.dirLightMovementDirection);
                    currShader->setVec3fv("lightColor", m_renderContext.dirLightMovementColor);
                }
                //LOG_D("per-shader draws with shader: " << currShader->getID());

                lastShader = currShader;
            }

            // draws per-material (sometimes)
            currMaterial->apply();
            //LOG_D("per-material draws with shader: " << currShader->getID());

            lastMaterial = currMaterial;
        }

        assert(lastMaterial != nullptr);
        assert(lastShader != nullptr);

        // draws per-entity (always)
        lastShader->setMat4fv("model", cmd.modelMatrix);
        lastShader->setMat3fv("normalMatrix", cmd.normalMatrix);
        //LOG_D("per-entity draws with shader: " << lastShader->getID());

        cmd.model->draw(*lastShader);
    }
}

void RenderSystem::endFrame() {
    m_renderer->endFrame();
}

void RenderSystem::endFrameMinimap() {
    m_renderer->endFrameMinimap();
}

void RenderSystem::renderImmediate() {
    if (m_renderDebugMode == RenderDebugMode::NONE) {
        return;
    }
    if (m_renderImmediateCommands.empty()) {
        LOG_D("nothing to render immediately, sad QQ");
        return;
    }

    //RenderDebugMode::AABB
    //RenderDebugMode::LIGHTS
    m_renderer->renderImmediate(RenderState::BEFORE);

    auto shader = ResourceManager::getInstance().getShader("simple_shader");
    //shader->use();
    shader->setMat4fv("view", m_renderContext.cameraView);
    shader->setMat4fv("projection", m_renderContext.cameraProjection);
    for (auto& cmd : m_renderImmediateCommands) {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, cmd.center);
        model = glm::scale(model, cmd.size);
        shader->setMat4fv("model", model);
        shader->setBool("material.hasDiffuseColor", false);
        shader->setBool("custom.hasCustomColor", true);
        shader->setVec3fv("custom.customColor", cmd.color);

        m_renderer->renderImmediate(RenderState::THIS);
    }

    m_renderer->renderImmediate(RenderState::AFTER);

    m_renderImmediateCommands.clear();
}

void RenderSystem::toggleRasterizationMode() {
    m_renderer->toggleRasterizationMode();
}

void RenderSystem::toggleRenderDebugMode() {
    m_renderDebugMode = Utils::Enum::getNext(m_renderDebugMode);
    LOG_D("Changed RenderDebugMode to: " << Utils::Enum::getName(m_renderDebugMode));
}