#include "../configs/log_config.hpp"
#include "../configs/math_config.hpp"
#include "../ecs/components/ai_component.hpp"
#include "../ecs/components/camera_component.hpp"
#include "../ecs/components/dir_light_movement_component.hpp"
#include "../ecs/components/identity_component.hpp"
#include "../ecs/components/physics_component.hpp"
#include "../ecs/components/player_component.hpp"
#include "../ecs/components/render_component.hpp"
#include "../ecs/components/stats_component.hpp"
#include "../ecs/components/transform_component.hpp"
#include "../ecs/entites/entity.hpp"
#include "../ecs/registry.h"
#include "../graphics/material.h"
#include "../graphics/mesh.h"
#include "../graphics/mesh_generator.h"
#include "../graphics/model.h"
#include "../managers/resource_manager.h"
#include "../utils/color_constants.hpp"
#include "../utils/math_utils.hpp"
#include "../utils/stats_constants.hpp"
#include "scene.h"
#include "soldier_scene.h"
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

SoldierScene::SoldierScene() = default;

bool SoldierScene::init(Registry& registry) {
    //       ▄████████    ▄████████    ▄████████    ▄████████     ███        ▄████████ 
    //      ███    ███   ███    ███   ███    ███   ███    ███ ▀█████████▄   ███    ███ 
    //      ███    ███   ███    █▀    ███    █▀    ███    █▀     ▀███▀▀██   ███    █▀  
    //      ███    ███   ███          ███         ▄███▄▄▄         ███   ▀   ███        
    //    ▀███████████ ▀███████████ ▀███████████ ▀▀███▀▀▀         ███     ▀███████████ 
    //      ███    ███          ███          ███   ███    █▄      ███              ███ 
    //      ███    ███    ▄█    ███    ▄█    ███   ███    ███     ███        ▄█    ███ 
    //      ███    █▀   ▄████████▀   ▄████████▀    ██████████    ▄████▀    ▄████████▀  
    // MODELS
    ResourceManager::getInstance().loadModel("gizmo_model", "../assets/models/Gizmo.fbx");
    ResourceManager::getInstance().loadModel("player_model", "../assets/models/RiggedFpsArms.fbx");
    ResourceManager::getInstance().loadModel("soldier_model", "../assets/models/Soldier.glb");
    glm::vec3 offset = glm::vec3(8.0f, 5.0f, 5.0f);
    std::vector<glm::vec3> offsets{};
    for (unsigned int x = 0; x < 3; x++) {
        for (unsigned int y = 0; y < 3; y++) {
            for (unsigned int z = 0; z < 3; z++) {
                offsets.emplace_back(glm::vec3(offset.x * x, offset.y * y, offset.z * z));
            }
        }
    }
    ResourceManager::getInstance().loadModel("flamethrower_model", "../assets/models/flamethrower.glb", offsets);
    // SHADERS
    auto simpleShader = ResourceManager::getInstance().getShader("simple_shader");
    auto gizmoShader = ResourceManager::getInstance().getShader("gizmo_shader");
    auto lambertShader = ResourceManager::getInstance().getShader("lambert_shader");
    auto modelShader = ResourceManager::getInstance().getShader("model_shader");
    auto windowShader = ResourceManager::getInstance().getShader("window_shader");
    auto skyboxShader = ResourceManager::getInstance().getShader("skybox_shader");
    auto reflectiveBoxShader = ResourceManager::getInstance().getShader("reflective_box_shader");
    // MATERIALS
    ResourceManager::getInstance().loadMaterial("floor_material", simpleShader);
    ResourceManager::getInstance().loadMaterial("light_material", simpleShader);
    ResourceManager::getInstance().loadMaterial("grid_material", simpleShader);
    ResourceManager::getInstance().loadMaterial("gizmo_material", gizmoShader);
    ResourceManager::getInstance().loadMaterial("wall_material", lambertShader);
    ResourceManager::getInstance().loadMaterial("player_material", lambertShader);
    ResourceManager::getInstance().loadMaterial("soldier_material", modelShader);
    ResourceManager::getInstance().loadMaterial("flamethrower_material", modelShader);
    ResourceManager::getInstance().loadMaterial("window_material", windowShader);
    ResourceManager::getInstance().loadMaterial("skybox_material", skyboxShader);
    ResourceManager::getInstance().loadMaterial("reflective_box_material", reflectiveBoxShader);

    //       ▄▄▄▄███▄▄▄▄    ▄██████▄  ████████▄     ▄████████  ▄█          ▄████████ 
    //     ▄██▀▀▀███▀▀▀██▄ ███    ███ ███   ▀███   ███    ███ ███         ███    ███ 
    //     ███   ███   ███ ███    ███ ███    ███   ███    █▀  ███         ███    █▀  
    //     ███   ███   ███ ███    ███ ███    ███  ▄███▄▄▄     ███         ███        
    //     ███   ███   ███ ███    ███ ███    ███ ▀▀███▀▀▀     ███       ▀███████████ 
    //     ███   ███   ███ ███    ███ ███    ███   ███    █▄  ███                ███ 
    //     ███   ███   ███ ███    ███ ███   ▄███   ███    ███ ███▌    ▄    ▄█    ███ 
    //      ▀█   ███   █▀   ▀██████▀  ████████▀    ██████████ █████▄▄██  ▄████████▀  
    //                                                        ▀                      
    // --- floor
    glm::vec3 floorSize = glm::vec3(14.0f, 0.0f, 14.0f);
    auto floor = MeshGenerator::createPlane(floorSize.x, floorSize.z);
    auto floorM = std::make_unique<Mesh>(std::move(floor));
    auto floorMM = std::make_shared<Model>("floor_model", std::move(floorM), -floorSize * 0.5f, floorSize * 0.5f);
    ResourceManager::getInstance().addModel(std::move(floorMM));
    // --- wall
    glm::vec3 wallSize = glm::vec3(14.0f, 3.0f, 0.5f);
    auto wall = MeshGenerator::createWall(wallSize.x, wallSize.y, wallSize.z);
    auto wallM = std::make_unique<Mesh>(std::move(wall));
    auto wallMM = std::make_shared<Model>("wall_model", std::move(wallM), -wallSize * 0.5f, wallSize * 0.5f);
    ResourceManager::getInstance().addModel(std::move(wallMM));
    // --- light
    auto light = MeshGenerator::createCuboid(2.0f, 2.0f, 2.0f);
    auto lightM = std::make_unique<Mesh>(std::move(light));
    auto lightMM = std::make_shared<Model>("light_model", std::move(lightM));
    ResourceManager::getInstance().addModel(std::move(lightMM));
    // --- grid
    float gridSize = 18.0f;
    float gridStep = 1.0f;
    auto grid = MeshGenerator::createGrid(gridSize, gridStep);
    auto gridM = std::make_unique<Mesh>(std::move(grid));
    //gridM->setHasDiffuseColor(true);
    //gridM->setDiffuseColor(glm::vec3(1.0f, 0.0f, 0.5f));
    gridM->setDrawType(GL_LINES);
    auto gridMM = std::make_shared<Model>("grid_model", std::move(gridM));
    ResourceManager::getInstance().addModel(std::move(gridMM));
    // --- skybox
    auto skyboxTexture = ResourceManager::getInstance().getTexture("skybox_texture");
    auto skybox = MeshGenerator::createSkybox(skyboxTexture);
    auto skyboxM = std::make_unique<Mesh>(std::move(skybox));
    skyboxM->setTextureType(GL_TEXTURE_CUBE_MAP);
    auto skyboxMM = std::make_shared<Model>("skybox_model", std::move(skyboxM));
    ResourceManager::getInstance().addModel(std::move(skyboxMM));
    // --- stencil boxes
    auto stencilBox = MeshGenerator::createCuboid(3.0f, 3.0f, 3.0f);
    auto stencilBoxM = std::make_unique<Mesh>(std::move(stencilBox));
    auto stencilBoxMM = std::make_shared<Model>("stencil_box_model", std::move(stencilBoxM));
    ResourceManager::getInstance().addModel(std::move(stencilBoxMM));
    // --- blending window
    auto windowTexture = ResourceManager::getInstance().getTexture("window_texture");
    auto window = MeshGenerator::createPlane(2.0f, 2.0f, windowTexture);
    auto windowM = std::make_unique<Mesh>(std::move(window));
    auto windowMM = std::make_shared<Model>("window_model", std::move(windowM));
    ResourceManager::getInstance().addModel(std::move(windowMM));
    // --- blending grass
    auto grassTexture = ResourceManager::getInstance().getTexture("grass_texture");
    auto grass = MeshGenerator::createPlane(1.0f, 1.0f, grassTexture);
    auto grassM = std::make_unique<Mesh>(std::move(grass));
    auto grassMM = std::make_shared<Model>("grass_model", std::move(grassM));
    ResourceManager::getInstance().addModel(std::move(grassMM));
    // --- reflective box
    auto reflectiveBox = MeshGenerator::createCuboid(5.0f, 5.0f, 5.0f, skyboxTexture);
    auto reflectiveBoxM = std::make_unique<Mesh>(std::move(reflectiveBox));
    //reflectiveBoxM->setDrawType(GL_POINTS);
    reflectiveBoxM->setTextureType(GL_TEXTURE_CUBE_MAP);
    auto reflectiveBoxMM = std::make_shared<Model>("reflective_box_model", std::move(reflectiveBoxM));
    ResourceManager::getInstance().addModel(std::move(reflectiveBoxMM));

    //       ▄████████ ███▄▄▄▄       ███      ▄█      ███      ▄█     ▄████████    ▄████████ 
    //      ███    ███ ███▀▀▀██▄ ▀█████████▄ ███  ▀█████████▄ ███    ███    ███   ███    ███ 
    //      ███    █▀  ███   ███    ▀███▀▀██ ███▌    ▀███▀▀██ ███▌   ███    █▀    ███    █▀  
    //     ▄███▄▄▄     ███   ███     ███   ▀ ███▌     ███   ▀ ███▌  ▄███▄▄▄       ███        
    //    ▀▀███▀▀▀     ███   ███     ███     ███▌     ███     ███▌ ▀▀███▀▀▀     ▀███████████ 
    //      ███    █▄  ███   ███     ███     ███      ███     ███    ███    █▄           ███ 
    //      ███    ███ ███   ███     ███     ███      ███     ███    ███    ███    ▄█    ███ 
    //      ██████████  ▀█   █▀     ▄████▀   █▀      ▄████▀   █▀     ██████████  ▄████████▀  
    // --- floor
    auto floorModel = ResourceManager::getInstance().getModel("floor_model");
    auto floorMaterial = ResourceManager::getInstance().getMaterial("floor_material");
    if (floorModel && floorMaterial) {
        // MATERIAL UNIFORMS
        floorMaterial->addBoolUniform("material.hasDiffuseColor", false);
        floorMaterial->addBoolUniform("custom.hasCustomColor", true);
        floorMaterial->addVec3Uniform("custom.customColor", Constants::Color::NATGREEN);
        Entity floorE = registry.createEntity();
        registry.addComponent<IdentityComponent>(floorE, "floor");
        registry.addComponent<TransformComponent>(floorE, glm::vec3(floorSize.x / 2.0f + 2.0f, 0.0f, floorSize.z / 2.0f + 2.0f));
        registry.addComponent<PhysicsComponent>(floorE, floorModel->getAABBMin(), floorModel->getAABBMax());
        registry.addComponent<RenderComponent>(floorE, floorModel, floorMaterial);
    }
    // --- wall
    auto wallModel = ResourceManager::getInstance().getModel("wall_model");
    auto wallMaterial = ResourceManager::getInstance().getMaterial("wall_material");
    if (wallModel && wallMaterial) {
        wallMaterial->addBoolUniform("material.hasDiffuseColor", false);
        wallMaterial->addBoolUniform("custom.hasCustomColor", true);
        wallMaterial->addVec3Uniform("custom.customColor", Constants::Color::BROWN);
        glm::quat wRotQ = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        Entity wallE = registry.createEntity();
        registry.addComponent<IdentityComponent>(wallE, "wall_1");
        registry.addComponent<TransformComponent>(wallE, glm::vec3(2.0f, wallSize.y * 0.5f, 9.0f), wRotQ);
        registry.addComponent<PhysicsComponent>(wallE, wallModel->getAABBMin(), wallModel->getAABBMax());
        registry.addComponent<RenderComponent>(wallE, wallModel, wallMaterial);
        wRotQ = glm::angleAxis(glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        wallE = registry.createEntity();
        registry.addComponent<IdentityComponent>(wallE, "wall_2");
        registry.addComponent<TransformComponent>(wallE, glm::vec3(16.0f, wallSize.y * 0.5f, 9.0f), wRotQ);
        registry.addComponent<PhysicsComponent>(wallE, wallModel->getAABBMin(), wallModel->getAABBMax());
        registry.addComponent<RenderComponent>(wallE, wallModel, wallMaterial);
        wRotQ = glm::quat();
        wallE = registry.createEntity();
        registry.addComponent<IdentityComponent>(wallE, "wall_3");
        registry.addComponent<TransformComponent>(wallE, glm::vec3(9.0f, wallSize.y * 0.5f, 2.0f), wRotQ);
        registry.addComponent<PhysicsComponent>(wallE, wallModel->getAABBMin(), wallModel->getAABBMax());
        registry.addComponent<RenderComponent>(wallE, wallModel, wallMaterial);
    }
    // --- light
    auto lightModel = ResourceManager::getInstance().getModel("light_model");
    auto lightMaterial = ResourceManager::getInstance().getMaterial("light_material");
    if (lightModel && lightMaterial) {
        lightMaterial->addBoolUniform("material.hasDiffuseColor", false);
        lightMaterial->addBoolUniform("custom.hasCustomColor", true);
        lightMaterial->addVec3Uniform("custom.customColor", Constants::Color::WHITE);
        Entity lightE = registry.createEntity();
        registry.addComponent<IdentityComponent>(lightE, "light");
        registry.addComponent<TransformComponent>(lightE, glm::vec3(3.0f, 0.0f, 3.0f), glm::quat(), glm::vec3(0.2f));
        registry.addComponent<DirLightMovementComponent>(lightE, -glm::vec3(3.0f, 0.0f, 3.0f), Constants::Color::WHITE, true);
        registry.addComponent<RenderComponent>(lightE, lightModel, lightMaterial);
    }
    // --- grid
    auto gridModel = ResourceManager::getInstance().getModel("grid_model");
    auto gridMaterial = ResourceManager::getInstance().getMaterial("grid_material");
    if (gridModel && gridMaterial) {
        // same shader so it has to be set back to 'false'
        gridMaterial->addBoolUniform("custom.hasCustomColor", false);
        Entity gridE = registry.createEntity();
        registry.addComponent<IdentityComponent>(gridE, "grid");
        registry.addComponent<TransformComponent>(gridE, glm::vec3(gridSize * 0.5f));
        registry.addComponent<RenderComponent>(gridE, gridModel, gridMaterial);
    }
    // --- gizmo
    /*auto gizmoModel = ResourceManager::getInstance().getModel("gizmo_model");
    auto gizmoMaterial = ResourceManager::getInstance().getMaterial("gizmo_material");
    if (gizmoModel && gizmoMaterial) {
        Entity gizmoE = registry.createEntity();
        registry.addComponent<IdentityComponent>(gizmoE, "gizmo");
        registry.addComponent<TransformComponent>(gizmoE, glm::vec3(0.0f), glm::quat(), glm::vec3(7.5f));
        registry.addComponent<RenderComponent>(gizmoE, gizmoModel, gizmoMaterial);
    }*/
    // --- fps arms
    auto playerModel = ResourceManager::getInstance().getModel("player_model");
    auto playerMaterial = ResourceManager::getInstance().getMaterial("player_material");
    if (playerModel && playerMaterial) {
        Entity playerE = registry.createEntity();
        registry.addComponent<IdentityComponent>(playerE, "player");
        registry.addComponent<TransformComponent>(playerE, glm::vec3(9.0f, 0.0f, 14.0f), glm::quat(), glm::vec3(0.2f));
        registry.addComponent<PlayerComponent>(playerE, true);
        registry.addComponent<CameraComponent>(playerE, true);
        //(-8.917559, -5.276115, -1.064211)(3.635565, 5.276115, 1.111632)
        registry.addComponent<PhysicsComponent>(playerE, playerModel->getAABBMin() * 0.2f, playerModel->getAABBMax() * 0.2f, PhysicsLayer::TOP);
        registry.addComponent<RenderComponent>(playerE, playerModel, playerMaterial, RenderQueueType::TOP_LAYER);
    }
    // --- soldier
    auto soldierModel = ResourceManager::getInstance().getModel("soldier_model");
    auto soldierMaterial = ResourceManager::getInstance().getMaterial("soldier_material");
    if (soldierModel && soldierMaterial) {
        // MATERIAL UNIFORMS
        float spacing = 1.5f;
        for (unsigned int i{}; i < 49; i++) {
            unsigned int row = i / 7;
            unsigned int col = i % 7;
            glm::vec3 sPos = glm::vec3(3.0f, 0.01f, 3.0f) + glm::vec3(col * spacing, 0.0f, row * spacing);
            glm::quat sRotQ = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            Entity soldierE = registry.createEntity();
            registry.addComponent<IdentityComponent>(soldierE, "soldier_" + std::to_string(i), LayerID::SOLDIERS);
            registry.addComponent<TransformComponent>(soldierE, sPos, sRotQ, glm::vec3(100.0f));
            registry.addComponent<PhysicsComponent>(soldierE, soldierModel->getAABBMin(), soldierModel->getAABBMax(), PhysicsLayer::TOP);
            registry.addComponent<RenderComponent>(soldierE, soldierModel, soldierMaterial);
            if (i == 45) {
                registry.addComponent<AIComponent>(soldierE);
            }
        }
    }
    // --- flamethrower
    auto flamethrowerModel = ResourceManager::getInstance().getModel("flamethrower_model");
    auto flamethrowerMaterial = ResourceManager::getInstance().getMaterial("flamethrower_material");
    if (flamethrowerModel && flamethrowerMaterial) {
        Entity flamethrowerE = registry.createEntity();
        registry.addComponent<IdentityComponent>(flamethrowerE, "flamethrower");
        registry.addComponent<TransformComponent>(flamethrowerE, glm::vec3(5.0f, 0.0f, 22.0f));
        registry.addComponent<PhysicsComponent>(flamethrowerE, flamethrowerModel->getAABBMin(), flamethrowerModel->getAABBMax());
        registry.addComponent<RenderComponent>(flamethrowerE, flamethrowerModel, flamethrowerMaterial);
    }
    // --- skybox
    auto skyboxModel = ResourceManager::getInstance().getModel("skybox_model");
    auto skyboxMaterial = ResourceManager::getInstance().getMaterial("skybox_material");
    if (skyboxModel && skyboxMaterial) {
        Entity skyboxE = registry.createEntity();
        registry.addComponent<IdentityComponent>(skyboxE, "skybox");
        registry.addComponent<TransformComponent>(skyboxE, glm::vec3(0.0f));
        registry.addComponent<RenderComponent>(skyboxE, skyboxModel, skyboxMaterial, RenderQueueType::SKYBOX);
    }
    // --- stencil boxes
    auto stencilBoxModel = ResourceManager::getInstance().getModel("stencil_box_model");
    auto stencilBox1Material = ResourceManager::getInstance().getMaterial("window_material");
    auto stencilBox2Material = ResourceManager::getInstance().getMaterial("light_material");
    if (stencilBoxModel && stencilBox1Material && stencilBox2Material) {
        Entity stencilBoxE = registry.createEntity();
        registry.addComponent<IdentityComponent>(stencilBoxE, "stencil_box_1");
        registry.addComponent<TransformComponent>(stencilBoxE, glm::vec3(5.0f, 1.0f, 6.0f));
        //registry.addComponent<RenderComponent>(stencilBoxE, stencilBoxModel, stencilBox1Material, RenderQueueType::STENCIL);
        stencilBoxE = registry.createEntity();
        registry.addComponent<IdentityComponent>(stencilBoxE, "stencil_box_2");
        registry.addComponent<TransformComponent>(stencilBoxE, glm::vec3(5.0f, 1.0f, 6.0f), glm::quat(), glm::vec3(1.1f));
        //registry.addComponent<RenderComponent>(stencilBoxE, stencilBoxModel, stencilBox2Material, RenderQueueType::OUTLINE);
    }
    // --- window
    auto windowModel = ResourceManager::getInstance().getModel("window_model");
    auto windowMaterial = ResourceManager::getInstance().getMaterial("window_material");
    if (windowModel && windowMaterial) {
        Entity windowE = registry.createEntity();
        registry.addComponent<IdentityComponent>(windowE, "window_1");
        registry.addComponent<TransformComponent>(windowE, glm::vec3(-2.0f, 1.0f, 3.0f), glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)));
        registry.addComponent<RenderComponent>(windowE, windowModel, windowMaterial, RenderQueueType::BLENDING);
        windowE = registry.createEntity();
        registry.addComponent<IdentityComponent>(windowE, "window_2");
        registry.addComponent<TransformComponent>(windowE, glm::vec3(-3.0f, 1.0f, 4.0f), glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)));
        registry.addComponent<RenderComponent>(windowE, windowModel, windowMaterial, RenderQueueType::BLENDING);
    }
    // --- grass
    auto grassModel = ResourceManager::getInstance().getModel("grass_model");
    //auto windowMaterial = ResourceManager::getInstance().getMaterial("window_material");
    if (grassModel && windowMaterial) {
        Entity grassE = registry.createEntity();
        registry.addComponent<IdentityComponent>(grassE, "grass_1");
        registry.addComponent<TransformComponent>(grassE, glm::vec3(-2.0f, 1.0f, 5.0f), glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)));
        registry.addComponent<RenderComponent>(grassE, grassModel, windowMaterial, RenderQueueType::BLENDING);
        grassE = registry.createEntity();
        registry.addComponent<IdentityComponent>(grassE, "grass_2");
        registry.addComponent<TransformComponent>(grassE, glm::vec3(-2.0f, 1.0f, 2.0f), glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)));
        registry.addComponent<RenderComponent>(grassE, grassModel, windowMaterial, RenderQueueType::BLENDING);
    }
    // --- reflective box
    auto reflectiveBoxModel = ResourceManager::getInstance().getModel("reflective_box_model");
    auto reflectiveBoxMaterial = ResourceManager::getInstance().getMaterial("reflective_box_material");
    if (reflectiveBoxModel && reflectiveBoxMaterial) {
        Entity reflectiveBoxE = registry.createEntity();
        registry.addComponent<IdentityComponent>(reflectiveBoxE, "reflective_box");
        registry.addComponent<TransformComponent>(reflectiveBoxE, glm::vec3(15.0f, -2.5f, 25.0f));
        registry.addComponent<RenderComponent>(reflectiveBoxE, reflectiveBoxModel, reflectiveBoxMaterial);
    }

    return Scene::init(registry);
}

void SoldierScene::end(Registry& registry) {
    Scene::end(registry);
}