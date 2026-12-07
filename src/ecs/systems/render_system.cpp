#include "../../api/i_backend.h"
#include "../../configs/gl_config.hpp"
#include "../../configs/log_config.hpp"
#include "../../configs/math_config.hpp"
#include "../../graphics/frame_buffer.h"
#include "../../graphics/material.h"
#include "../../graphics/mesh.h"
#include "../../graphics/mesh_generator.h"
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
#include <string>
#include <vector>

RenderSystem::RenderSystem() = default;

bool RenderSystem::init(int screenWidth, int screenHeight) {
    //        ███        ▄████████ ▀████    ▐████▀     ███     ███    █▄     ▄████████    ▄████████    ▄████████ 
    //    ▀█████████▄   ███    ███   ███▌   ████▀  ▀█████████▄ ███    ███   ███    ███   ███    ███   ███    ███ 
    //       ▀███▀▀██   ███    █▀     ███  ▐███       ▀███▀▀██ ███    ███   ███    ███   ███    █▀    ███    █▀  
    //        ███   ▀  ▄███▄▄▄        ▀███▄███▀        ███   ▀ ███    ███  ▄███▄▄▄▄██▀  ▄███▄▄▄       ███        
    //        ███     ▀▀███▀▀▀        ████▀██▄         ███     ███    ███ ▀▀███▀▀▀▀▀   ▀▀███▀▀▀     ▀███████████ 
    //        ███       ███    █▄    ▐███  ▀███        ███     ███    ███ ▀███████████   ███    █▄           ███ 
    //        ███       ███    ███  ▄███     ███▄      ███     ███    ███   ███    ███   ███    ███    ▄█    ███ 
    //       ▄████▀     ██████████ ████       ███▄    ▄████▀   ████████▀    ███    ███   ██████████  ▄████████▀  
    //                                                                      ███    ███                           
    ResourceManager::getInstance().loadTexture("window_texture", "../assets/blending_transparent_window.png");
    ResourceManager::getInstance().loadTexture("grass_texture", "../assets/grass.png");
    ResourceManager::getInstance().loadTexture("potato_texture", "../assets/potato.jpg");
    ResourceManager::getInstance().allocateTextureMemory("container_texture", "../assets/container.jpg", screenWidth, screenHeight);
    std::vector<std::string> skybox = {
        "../assets/skybox/right.jpg", "../assets/skybox/left.jpg",
        "../assets/skybox/top.jpg",   "../assets/skybox/bottom.jpg",
        "../assets/skybox/front.jpg", "../assets/skybox/back.jpg"
    };
    ResourceManager::getInstance().loadCubeMapTexture("skybox_texture", skybox);

    //       ▄████████    ▄█    █▄       ▄████████ ████████▄     ▄████████    ▄████████    ▄████████ 
    //      ███    ███   ███    ███     ███    ███ ███   ▀███   ███    ███   ███    ███   ███    ███ 
    //      ███    █▀    ███    ███     ███    ███ ███    ███   ███    █▀    ███    ███   ███    █▀  
    //      ███         ▄███▄▄▄▄███▄▄   ███    ███ ███    ███  ▄███▄▄▄      ▄███▄▄▄▄██▀   ███        
    //    ▀███████████ ▀▀███▀▀▀▀███▀  ▀███████████ ███    ███ ▀▀███▀▀▀     ▀▀███▀▀▀▀▀   ▀███████████ 
    //             ███   ███    ███     ███    ███ ███    ███   ███    █▄  ▀███████████          ███ 
    //       ▄█    ███   ███    ███     ███    ███ ███   ▄███   ███    ███   ███    ███    ▄█    ███ 
    //     ▄████████▀    ███    █▀      ███    █▀  ████████▀    ██████████   ███    ███  ▄████████▀  
    //                                                                       ███    ███              
    ResourceManager::getInstance().loadShader("simple_shader", "../shaders/simple.vert", "../shaders/simple.frag");
    ResourceManager::getInstance().loadShader("gizmo_shader", "../shaders/gizmo.vert", "../shaders/gizmo.frag");
    ResourceManager::getInstance().loadShader("lambert_shader", "../shaders/lambert.vert", "../shaders/lambert.frag");
    ResourceManager::getInstance().loadShader("model_shader", "../shaders/model.vert", "../shaders/model.frag");
    ResourceManager::getInstance().loadShader("window_shader", "../shaders/window.vert", "../shaders/window.frag");
    ResourceManager::getInstance().loadShader("screen_tex_shader", "../shaders/screen_tex.vert", "../shaders/screen_tex.frag");
    ResourceManager::getInstance().loadShader("skybox_shader", "../shaders/skybox.vert", "../shaders/skybox.frag");
    ResourceManager::getInstance().loadShader("reflective_box_shader", "../shaders/reflective.vert", "../shaders/reflective.frag", "../shaders/reflective.geom");

    m_renderImmediateShader = ResourceManager::getInstance().getShader("simple_shader");
    m_screenTexShader = ResourceManager::getInstance().getShader("screen_tex_shader");

    //       ▄████████    ▄████████ ▀█████████▄  ▀█████████▄  
    //      ███    ███   ███    ███   ███    ███   ███    ███ 
    //      ███    ███   ███    ███   ███    ███   ███    ███ 
    //      ███    ███   ███    ███  ▄███▄▄▄██▀   ▄███▄▄▄██▀  
    //    ▀███████████ ▀███████████ ▀▀███▀▀▀██▄  ▀▀███▀▀▀██▄  
    //      ███    ███   ███    ███   ███    ██▄   ███    ██▄ 
    //      ███    ███   ███    ███   ███    ███   ███    ███ 
    //      ███    █▀    ███    █▀  ▄█████████▀  ▄█████████▀  
    auto aabbM = MeshGenerator::createAABB(1.0f, 1.0f, 1.0f);
    m_aabbMesh = std::make_unique<Mesh>(std::move(aabbM));
    m_aabbMesh->setDrawType(GL_LINES);

    //       ▄████████    ▄████████    ▄████████   ▄▄▄▄███▄▄▄▄      ▄████████         
    //      ███    ███   ███    ███   ███    ███ ▄██▀▀▀███▀▀▀██▄   ███    ███         
    //      ███    █▀    ███    ███   ███    ███ ███   ███   ███   ███    █▀          
    //     ▄███▄▄▄      ▄███▄▄▄▄██▀   ███    ███ ███   ███   ███  ▄███▄▄▄             
    //    ▀▀███▀▀▀     ▀▀███▀▀▀▀▀   ▀███████████ ███   ███   ███ ▀▀███▀▀▀             
    //      ███        ▀███████████   ███    ███ ███   ███   ███   ███    █▄          
    //      ███          ███    ███   ███    ███ ███   ███   ███   ███    ███         
    //      ███          ███    ███   ███    █▀   ▀█   ███   █▀    ██████████         
    //                   ███    ███                                                   
    //    ▀█████████▄  ███    █▄     ▄████████    ▄████████    ▄████████    ▄████████ 
    //      ███    ███ ███    ███   ███    ███   ███    ███   ███    ███   ███    ███ 
    //      ███    ███ ███    ███   ███    █▀    ███    █▀    ███    █▀    ███    ███ 
    //     ▄███▄▄▄██▀  ███    ███  ▄███▄▄▄      ▄███▄▄▄      ▄███▄▄▄      ▄███▄▄▄▄██▀ 
    //    ▀▀███▀▀▀██▄  ███    ███ ▀▀███▀▀▀     ▀▀███▀▀▀     ▀▀███▀▀▀     ▀▀███▀▀▀▀▀   
    //      ███    ██▄ ███    ███   ███          ███          ███    █▄  ▀███████████ 
    //      ███    ███ ███    ███   ███          ███          ███    ███   ███    ███ 
    //    ▄█████████▀  ████████▀    ███          ███          ██████████   ███    ███ 
    //                                                                     ███    ███ 
    if (m_renderConfiguration.postProcessing) {
        auto containerTexture = ResourceManager::getInstance().getTexture("container_texture");
        auto fboM = MeshGenerator::createScreenQuad(2.0f, 2.0f, containerTexture);
        m_framebufferMesh = std::make_unique<Mesh>(std::move(fboM));
        //m_framebufferMesh->setDrawType(GL_POINTS);
        m_screenFbo = std::make_unique<FrameBuffer>(containerTexture);
    }

    //    ███    █▄  ▀█████████▄   ▄██████▄  
    //    ███    ███   ███    ███ ███    ███ 
    //    ███    ███   ███    ███ ███    ███ 
    //    ███    ███  ▄███▄▄▄██▀  ███    ███ 
    //    ███    ███ ▀▀███▀▀▀██▄  ███    ███ 
    //    ███    ███   ███    ██▄ ███    ███ 
    //    ███    ███   ███    ███ ███    ███ 
    //    ████████▀  ▄█████████▀   ▀██████▀  
    auto gizmoShader = ResourceManager::getInstance().getShader("gizmo_shader");
    auto lambertShader = ResourceManager::getInstance().getShader("lambert_shader");
    auto modelShader = ResourceManager::getInstance().getShader("model_shader");
    auto windowShader = ResourceManager::getInstance().getShader("window_shader");
    auto skyboxShader = ResourceManager::getInstance().getShader("skybox_shader");
    auto reflectiveBoxShader = ResourceManager::getInstance().getShader("reflective_box_shader");
    
    unsigned int m_renderImmediateShaderMatricesIndex = glGetUniformBlockIndex(m_renderImmediateShader->getID(), "Matrices");
    unsigned int gizmoShaderMatricesIndex = glGetUniformBlockIndex(gizmoShader->getID(), "Matrices");
    unsigned int lambertShaderMatricesIndex = glGetUniformBlockIndex(lambertShader->getID(), "Matrices");
    unsigned int modelShaderMatricesIndex = glGetUniformBlockIndex(modelShader->getID(), "Matrices");
    unsigned int windowShaderMatricesIndex = glGetUniformBlockIndex(windowShader->getID(), "Matrices");
    unsigned int skyboxShaderMatricesIndex = glGetUniformBlockIndex(skyboxShader->getID(), "Matrices");
    unsigned int reflectiveBoxMatricesIndex = glGetUniformBlockIndex(reflectiveBoxShader->getID(), "Matrices");
    
    glUniformBlockBinding(m_renderImmediateShader->getID(), m_renderImmediateShaderMatricesIndex, 0);
    glUniformBlockBinding(gizmoShader->getID(), gizmoShaderMatricesIndex, 0);
    glUniformBlockBinding(lambertShader->getID(), lambertShaderMatricesIndex, 0);
    glUniformBlockBinding(modelShader->getID(), modelShaderMatricesIndex, 0);
    glUniformBlockBinding(windowShader->getID(), windowShaderMatricesIndex, 0);
    glUniformBlockBinding(skyboxShader->getID(), skyboxShaderMatricesIndex, 0);
    glUniformBlockBinding(reflectiveBoxShader->getID(), reflectiveBoxMatricesIndex, 0);

    glGenBuffers(1, &uboMatrices);
    glBindBuffer(GL_UNIFORM_BUFFER, uboMatrices);
    glBufferData(GL_UNIFORM_BUFFER, 2 * sizeof(glm::mat4), NULL, GL_STATIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    //glBindBufferBase(GL_UNIFORM_BUFFER, 2, uboMatrices);
    // target, index, buffer (ubo), offset, size
    glBindBufferRange(GL_UNIFORM_BUFFER, 0, uboMatrices, 0, 2 * sizeof(glm::mat4));

    // FIXME hardcoded max: 100
    m_opaqueQueue.reserve(100);
    m_skyboxQueue.reserve(100);
    m_stencilQueue.reserve(100);
    m_outlineQueue.reserve(100);
    m_blendingQueue.reserve(100);
    m_topLayerQueue.reserve(100);
    m_uiQueue.reserve(100);

    // GL_POINTS size
    //glEnable(GL_PROGRAM_POINT_SIZE);

    return true;
}

void RenderSystem::beginFrame(int width, int height) const {
    int x = 0;
    int y = 0;

    // Viewport
    glViewport(x, y, width, height);

    // Z-Depth Test
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // Face Culling
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // Clear Buffers
    glClearColor(0.1f, 0.1f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

void RenderSystem::beginFrameMinimap(int minimapWidth, int minimapHeight) {
    int x = minimapWidth * 3;
    int y = minimapHeight * 3;

    glViewport(x, y, minimapWidth, minimapHeight);

    // Scissor Test
    glEnable(GL_SCISSOR_TEST);
    glScissor(x, y, minimapWidth, minimapHeight);

    glClearColor(0.2f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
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
    case RenderQueueType::SKYBOX:
        m_skyboxQueue.push_back(command);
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
    case RenderQueueType::TOP_LAYER:
        m_topLayerQueue.push_back(command);
        break;
    case RenderQueueType::UI:
        m_uiQueue.push_back(command);
        break;
    }
}

// ORDER: opaque -> skybox -> transparent back-to-front -> top-layer -> ui
void RenderSystem::execute() {
    if (m_renderConfiguration.postProcessing) {
        m_screenFbo->bind();

        glEnable(GL_DEPTH_TEST);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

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

    //       ▄████████    ▄█   ▄█▄ ▄██   ▄   ▀█████████▄   ▄██████▄  ▀████    ▐████▀ 
    //      ███    ███   ███ ▄███▀ ███   ██▄   ███    ███ ███    ███   ███▌   ████▀  
    //      ███    █▀    ███▐██▀   ███▄▄▄███   ███    ███ ███    ███    ███  ▐███    
    //      ███         ▄█████▀    ▀▀▀▀▀▀███  ▄███▄▄▄██▀  ███    ███    ▀███▄███▀    
    //    ▀███████████ ▀▀█████▄    ▄██   ███ ▀▀███▀▀▀██▄  ███    ███    ████▀██▄     
    //             ███   ███▐██▄   ███   ███   ███    ██▄ ███    ███   ▐███  ▀███    
    //       ▄█    ███   ███ ▀███▄ ███   ███   ███    ███ ███    ███  ▄███     ███▄  
    //     ▄████████▀    ███   ▀█▀  ▀█████▀  ▄█████████▀   ▀██████▀  ████       ███▄ 
    //                   ▀                                                           
    if (!m_skyboxQueue.empty()) {
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);

        m_sortQueueByMaterial(m_skyboxQueue);
        m_renderSortedQueue(m_skyboxQueue, "skybox pass", m_renderContext.cameraProjection, m_renderContext.noTranslationCameraView);

        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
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
        glEnable(GL_STENCIL_TEST);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        glStencilMask(0xFF);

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
        glDisable(GL_DEPTH_TEST);
        glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
        glStencilMask(0x00);

        m_sortQueueByMaterial(m_outlineQueue);
        m_renderSortedQueue(m_outlineQueue, "outline pass", m_renderContext.cameraProjection, m_renderContext.cameraView);

        glEnable(GL_DEPTH_TEST);
        glStencilFunc(GL_ALWAYS, 0, 0xFF);
        glStencilMask(0xFF);
        glDisable(GL_STENCIL_TEST);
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
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        // src: factor == source color vector, dst: factor == 1 - source color vector
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        //glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);

        m_sortQueueByDistance(m_blendingQueue);
        m_renderSortedQueue(m_blendingQueue, "blending pass", m_renderContext.cameraProjection, m_renderContext.cameraView);

        glEnable(GL_CULL_FACE);
        glDisable(GL_BLEND);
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
        glClear(GL_DEPTH_BUFFER_BIT);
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

    if (m_renderConfiguration.postProcessing) {
        m_screenFbo->unbind();

        glDisable(GL_DEPTH_TEST);
        //glDisable(GL_CULL_FACE);
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        m_screenTexShader->use();
        m_framebufferMesh->draw(*m_screenTexShader);
    }

    m_opaqueQueue.clear();
    m_skyboxQueue.clear();
    m_stencilQueue.clear();
    m_outlineQueue.clear();
    m_blendingQueue.clear();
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

void RenderSystem::m_renderSortedQueue(const std::vector<RenderCommand>& queue, const std::string& name, const glm::mat4& projection, const glm::mat4& view) const {
    if (queue.empty()) {
        //LOG_D("Empty queue for: " << name << " - nothing to render");
        return;
    } else {
        //LOG_D("--- " << name);
    }

    // UBO draws (once per queue)
    glBindBuffer(GL_UNIFORM_BUFFER, uboMatrices);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), glm::value_ptr(projection));
    //glBindBuffer(GL_UNIFORM_BUFFER, 0);
    //glBindBuffer(GL_UNIFORM_BUFFER, uboMatrices);
    glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), glm::value_ptr(view));
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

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
                //currShader->setMat4fv("projection", projection);
                //currShader->setMat4fv("view", view);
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
        lastShader->setFloat("time", (float)glfwGetTime());
        //LOG_D("per-entity draws with shader: " << lastShader->getID());

        cmd.model->draw(*lastShader);
    }
}

void RenderSystem::endFrame(GLFWwindow* window) {
    // no need to unbind it every time but w/e
    glBindVertexArray(0);

    //glDisable(GL_DEPTH_TEST);
    //glDisable(GL_STENCIL_TEST);
    //glDisable(GL_BLEND);

    glfwSwapBuffers(window);
}

void RenderSystem::endFrameMinimap() {
    glDisable(GL_SCISSOR_TEST);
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
    glDisable(GL_DEPTH_TEST);
    m_renderImmediateShader->use();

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

        m_aabbMesh->draw(*m_renderImmediateShader);
    }

    glEnable(GL_DEPTH_TEST);
    m_renderImmediateCommands.clear();
}

void RenderSystem::toggleRasterizationMode() {
    m_rasterizationMode = Utils::Enum::getNext(m_rasterizationMode);
    // standard, lines (wireframe), points
    glPolygonMode(GL_FRONT_AND_BACK, static_cast<GLenum>(m_rasterizationMode));
    LOG_D("Changed polygon rasterization mode to: " << Utils::Enum::getName(m_rasterizationMode));
}

void RenderSystem::toggleRenderDebugMode() {
    m_renderDebugMode = Utils::Enum::getNext(m_renderDebugMode);
    LOG_D("Changed RenderDebugMode to: " << Utils::Enum::getName(m_renderDebugMode));
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    // crazy static BS
    IBackEnd* backEnd = static_cast<IBackEnd*>(glfwGetWindowUserPointer(window));
    backEnd->getCameraSystem().updateAspect(backEnd->getRegistry(), width, height);
    backEnd->setViewport(0, 0, width, height);
}