#pragma once

#include "../graphics/graphics_types.hpp"
#include "../graphics/material.h"
#include "../graphics/mesh.h"
#include "../graphics/model.h"
#include <assimp/scene.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct TextureFormats {
	GLenum internal; // GPU
	GLenum data;	 // CPU buffer
};

class ResourceManager {
public:
	// Meyer's Singleton
	static ResourceManager& getInstance();
	ResourceManager(const ResourceManager&) = delete;
	void operator=(const ResourceManager&) = delete;

	// add model with mesh from MeshGenerator
	void addModel(std::shared_ptr<Model> model);
	void loadModel(const std::string& name, const std::string& path, const std::vector<glm::vec3>& offsets = {});
	void loadShader(const std::string& name, const char* vertPath, const char* fragPath, const char* geomPath = nullptr);
	void loadMaterial(const std::string& name, std::shared_ptr<Shader> shader);
	void loadCubeMapTexture(const std::string& name, const std::vector<std::string>& cubeMapPaths);
	// manually load texture from file
	void loadTexture(const std::string& name, const char* path, const std::string& typeName = "diffuse");
	// framebuffer
	void allocateTextureMemory(const std::string& name, const char* path, int width, int height, const std::string& typeName = "diffuse");

	std::shared_ptr<Model> getModel(const std::string& name);
	std::shared_ptr<Shader> getShader(const std::string& name);
	std::shared_ptr<Material> getMaterial(const std::string& name);
	std::shared_ptr<Texture> getTexture(const std::string& name);
	// used by Assimp to load textures from Model
	std::shared_ptr<Texture> getTexture(const std::string& modelName, const std::string& path, const std::string& typeName, const aiScene* scene);

	void reloadShaders();

private:
	// hidden constructor
	ResourceManager();

	std::unordered_map<std::string, std::shared_ptr<Model>> m_models{};
	std::unordered_map<std::string, std::shared_ptr<Shader>> m_shaders{};
	std::unordered_map<std::string, std::shared_ptr<Material>> m_materials{};
	std::unordered_map<std::string, std::shared_ptr<Texture>> m_textures{};

	unsigned int m_loadTextureFromMemory(const aiTexture* textureMem, const std::string& path);
	unsigned int m_loadTextureFromFile(const std::string& path);
	unsigned int m_loadCubeMapTextureFromFile(const std::vector<std::string>& cubeMapPaths);
	unsigned int m_allocateTextureMemoryFromFile(const std::string& path, int width, int height);
	TextureFormats m_resolveTextureFormats(int channels, bool isBGR);
	void m_uploadToGPU(unsigned char* data, unsigned int textureID, int width, int height, int channels, bool isBGR);
	void m_uploadCubeMapToGPU(unsigned char* data, unsigned int textureID, int width, int height, int channels, bool isBGR, int index);
};