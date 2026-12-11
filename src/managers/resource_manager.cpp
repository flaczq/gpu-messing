#include "../../libs/stb_image.h"
#include "../configs/log_config.hpp"
#include "../graphics/graphics_types.hpp"
#include "../graphics/material.h"
#include "../graphics/model.h"
#include "../graphics/shader.h"
#include "resource_manager.h"
#include <assimp/scene.h>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

ResourceManager& ResourceManager::getInstance() {
	static ResourceManager instance;
	return instance;
}

ResourceManager::ResourceManager() = default;

void ResourceManager::addModel(std::shared_ptr<Model> model) {
	const std::string& name = model->getName();
	if (m_models.find(name) != m_models.end()) {
		LOG("Already added Model: " << name);
		return;
	}

	m_models[name] = std::move(model);
	LOG("Added Model: " << name << " with mesh from MeshGenerator");
}

void ResourceManager::loadModel(const std::string& name, const std::string& path, const std::vector<glm::vec3>& offsets) {
	if (m_models.find(name) != m_models.end()) {
		LOG("Already loaded Model: " << name);
		return;
	}

	bool isInstanced = offsets.size() > 1;
	m_models[name] = std::make_shared<Model>(name, path, isInstanced, offsets);
	LOG("Loaded Model: " << name << " from path: " << path);
}

void ResourceManager::loadShader(const std::string& name, const char* vertPath, const char* fragPath, const char* geomPath) {
	if (m_shaders.find(name) != m_shaders.end()) {
		LOG("Already loaded shader: " << name);
		return;
	}

	m_shaders[name] = std::make_shared<Shader>(vertPath, fragPath, geomPath);
	LOG("Loaded Shader: " << name << " (ID: " << m_shaders[name]->getID() << ") from path: " << vertPath << " and " << fragPath << (geomPath != nullptr ? (std::string(" and ") + geomPath) : ""));
}

void ResourceManager::loadMaterial(const std::string& name, std::shared_ptr<Shader> shader) {
	if (m_materials.find(name) != m_materials.end()) {
		LOG("Already loaded Material: " << name);
		return;
	}

	m_materials[name] = std::make_shared<Material>(name, shader);
	LOG("Loaded Material: " << name << " with shader ID: " << shader->getID());
}

void ResourceManager::loadTexture(const std::string& name, const char* path, const std::string& typeName) {
	if (m_textures.find(name) != m_textures.end()) {
		LOG("Already loaded Texture: " << name);
		return;
	}

	unsigned int textureID = m_loadTextureFromFile(path);
	auto texture = std::make_shared<Texture>();
	texture->id = textureID;
	texture->type = typeName;
	texture->path = path;

	m_textures[name] = std::move(texture);
	LOG("Loaded Texture: " << name << " from path : " << path);
}

void ResourceManager::loadCubeMapTexture(const std::string& name, const std::vector<std::string>& cubeMapPaths) {
	if (m_textures.find(name) != m_textures.end()) {
		LOG("Already loaded Texture: " << name);
		return;
	}

	unsigned int textureID = m_loadCubeMapTextureFromFile(cubeMapPaths);
	auto texture = std::make_shared<Texture>();
	texture->id = textureID;
	texture->type = "cubemap";
	// FIXME save all paths
	texture->path = cubeMapPaths[0];

	m_textures[name] = std::move(texture);
	LOG("Loaded CubeMap Texture: " << name << " from path (0): " << cubeMapPaths[0]);
}

void ResourceManager::allocateTextureMemory(const std::string& name, const char* path, int width, int height, const std::string& typeName) {
	if (m_textures.find(name) != m_textures.end()) {
		LOG("Already allocated Texture memory: " << name);
		return;
	}

	unsigned int textureID = m_allocateTextureMemoryFromFile(path, width, height);
	auto texture = std::make_shared<Texture>();
	texture->id = textureID;
	texture->type = typeName;
	texture->path = path;

	m_textures[name] = std::move(texture);
	LOG("Allocated Texture memory: " << name << " from path: " << path);
}

std::shared_ptr<Model> ResourceManager::getModel(const std::string& name) {
	auto it = m_models.find(name);
	if (it == m_models.end()) {
		LOG_E("RESOURCE_MANAGER::GET_MODEL_NULLPTR: " << name);
		return nullptr;
	}

	return it->second;
}

std::shared_ptr<Shader> ResourceManager::getShader(const std::string& name) {
	auto it = m_shaders.find(name);
	if (it == m_shaders.end()) {
		LOG_E("RESOURCE_MANAGER::GET_SHADER_NULLPTR: " << name);
		return nullptr;
	}

	return it->second;
}

std::shared_ptr<Material> ResourceManager::getMaterial(const std::string& name) {
	auto it = m_materials.find(name);
	if (it == m_materials.end()) {
		LOG_E("RESOURCE_MANAGER::GET_MATERIAL_NULLPTR: " << name);
		return nullptr;
	}

	return it->second;
}

std::shared_ptr<Texture> ResourceManager::getTexture(const std::string& name) {
	auto it = m_textures.find(name);
	if (it == m_textures.end()) {
		LOG_E("RESOURCE_MANAGER::GET_TEXTURE_NULLPTR: " << name);
		return nullptr;
	}

	return it->second;
}

std::shared_ptr<Texture> ResourceManager::getTexture(const std::string& modelName, const std::string& path, const std::string& typeName, const aiScene* scene) {
	// filename for Assimp
	size_t lastSlash = path.find_last_of('/');
	std::string name = (lastSlash == std::string::npos) ? path : path.substr(lastSlash + 1);
	std::string uniqueName = name + "_" + modelName;

	auto it = m_textures.find(uniqueName);
	// just load if texture is cached
	if (it != m_textures.end()) {
		LOG_D("Using cache for Texture: " << uniqueName);
		return it->second;
	}

	auto texture = std::make_shared<Texture>();
	texture->type = typeName;
	texture->path = path;

	// check if texture is embedded (.glb file)
	if (scene) {
		const aiTexture* embeddedTexture = scene->GetEmbeddedTexture(name.c_str());
		// again check if texture is embedded or outside (.png file)
		if (embeddedTexture) {
			texture->id = m_loadTextureFromMemory(embeddedTexture, path);
		} else {
			texture->id = m_loadTextureFromFile(path);
		}
	} else {
		texture->id = m_loadTextureFromFile(path);
	}

	m_textures[uniqueName] = std::move(texture);
	return m_textures[uniqueName];
}

void ResourceManager::reloadShaders() {
	for (const auto& [name, shader] : m_shaders) {
		shader->reload();
	}
	LOG_D("Hot-loaded " << m_shaders.size() << " shaders...");
}

unsigned int ResourceManager::m_loadTextureFromMemory(const aiTexture* textureMem, const std::string& path) {
	unsigned int textureID;
	glGenTextures(1, &textureID);
	//stbi_set_flip_vertically_on_load(true);

	int width, height, channels;
	unsigned char* data;
	bool isStbiData = false;
	bool isBGR = false;
	if (textureMem->mHeight == 0) {
		// compressed texture format (PNG/JPG), force 4 channels (RGBA)
		data = stbi_load_from_memory(reinterpret_cast<unsigned char*>(textureMem->pcData), textureMem->mWidth, &width, &height, &channels, 4);
		// just to be sure
		channels = 4;
		isStbiData = true;
		isBGR = false;
	} else {
		// raw data (ARGB/BGRA)
		width = textureMem->mWidth;
		height = textureMem->mHeight;
		// 4 bytes
		unsigned int bufforSize = width * height * 4;
		// allocate buffor
		data = (unsigned char*)malloc(bufforSize);
		if (data) {
			memcpy(data, textureMem->pcData, bufforSize);
		}
		channels = 4;
		isStbiData = false;
		isBGR = true;
	}

	if (data) {
		m_uploadToGPU(data, textureID, width, height, channels, isBGR);

		if (isStbiData) {
			stbi_image_free(data);
		} else {
			free(data);
		}
	} else {
		LOG_E("RESOURCE_MANAGER::ASSIMP_LOAD_TEXTURE_FROM_MEMORY_FAILED: " << path);
	}

	return textureID;
}

unsigned int ResourceManager::m_loadTextureFromFile(const std::string& path) {
	unsigned int textureID;
	glGenTextures(1, &textureID);
	//stbi_set_flip_vertically_on_load(true);

	int width, height, channels;
	unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 0);
	if (data) {
		// always RGB/RGBA so isBGR = false
		bool isBGR = false;
		m_uploadToGPU(data, textureID, width, height, channels, isBGR);
		stbi_image_free(data);
	} else {
		LOG_E("RESOURCE_MANAGER::ASSIMP_LOAD_TEXTURE_FROM_FILE_FAILED: " << path);
	}

	return textureID;
}

unsigned int ResourceManager::m_loadCubeMapTextureFromFile(const std::vector<std::string>& cubeMapPaths) {
	unsigned int textureID;
	glGenTextures(1, &textureID);

	int width, height, channels;
	unsigned char* data;
	bool isBGR = false;
	for (unsigned int i{}; i < cubeMapPaths.size(); i++) {
		data = stbi_load(cubeMapPaths[i].c_str(), &width, &height, &channels, 0);
		if (data) {
			m_uploadCubeMapToGPU(data, textureID, width, height, channels, isBGR, i);
			stbi_image_free(data);
		} else {
			LOG_E("RESOURCE_MANAGER::ASSIMP_LOAD_CUBE_MAP_TEXTURE_FROM_FILE_FAILED: " << cubeMapPaths[i]);
		}
	}

	return textureID;
}

unsigned int ResourceManager::m_allocateTextureMemoryFromFile(const std::string& path, int width, int height) {
	unsigned int textureID;
	glGenTextures(1, &textureID);

	unsigned char* data = NULL;
	int channels = 3;
	bool isBGR = false;
	m_uploadToGPU(data, textureID, width, height, channels, isBGR);

	return textureID;
}

TextureFormats ResourceManager::m_resolveTextureFormats(int channels, bool isBGR) {
	switch (channels) {
		case 1:
			return { GL_RED, GL_RED };
		case 3: {
			GLenum both = (isBGR) ? GL_BGR : GL_RGB;
			return { both, both };
		}
		case 4: {
			GLenum data = (isBGR) ? GL_BGRA : GL_RGBA;
			return { GL_RGBA, data };
		}
		default:
			return { GL_RGBA, GL_RGBA };
	}
}

void ResourceManager::m_uploadToGPU(unsigned char* data, unsigned int textureID, int width, int height, int channels, bool isBGR) {
	TextureFormats formats = m_resolveTextureFormats(channels, isBGR);

	glBindTexture(GL_TEXTURE_2D, textureID);
	glTexImage2D(GL_TEXTURE_2D, 0, formats.internal, width, height, 0, formats.data, GL_UNSIGNED_BYTE, data);
	glGenerateMipmap(GL_TEXTURE_2D);

	// filter params
	GLenum wrapMode = (formats.internal == GL_RGBA) ? GL_CLAMP_TO_EDGE : GL_REPEAT;
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

void ResourceManager::m_uploadCubeMapToGPU(unsigned char* data, unsigned int textureID, int width, int height, int channels, bool isBGR, int index) {
	assert(index >= 0 && index <= 5);
	TextureFormats formats = m_resolveTextureFormats(channels, isBGR);

	glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);
	glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + index, 0, formats.internal, width, height, 0, formats.data, GL_UNSIGNED_BYTE, data);
	
	// last texture
	if (index == 5) {
		glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
}