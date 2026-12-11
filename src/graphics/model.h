#pragma once

#include "../configs/math_config.hpp"
#include "graphics_types.hpp"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Shader;
class Mesh;

class Model {
public:
	Model(const std::string& name, const std::string& path, bool instanced = false, const std::vector<glm::vec3>& instancedOffsets = {});
	Model(const std::string& name, std::unique_ptr<Mesh> mesh, glm::vec3 AABBMin = glm::vec3(-0.5f), glm::vec3 AABBMax = glm::vec3(0.5f));
	~Model();

	const std::string& getName() const { return m_name; }
	glm::vec3 getAABBMin() const { return m_AABBMin; }
	glm::vec3 getAABBMax() const { return m_AABBMax; }
	std::vector<glm::vec3> getInstancedOffsets() const { return m_instancedOffsets; }

	void draw(const Shader& shader);

private:
	std::string m_name{};
	std::string m_directory{};
	std::vector<std::unique_ptr<Mesh>> m_meshes{};
	glm::vec3 m_AABBMin{};
	glm::vec3 m_AABBMax{};
	bool m_instanced{};
	std::vector<glm::vec3> m_instancedOffsets{};

	void m_loadModel(const std::string& path);
	void m_processNode(const aiNode* node, const aiScene* scene);
	std::unique_ptr<Mesh> m_processMesh(const aiMesh* mesh, const aiScene* scene);
	std::vector<std::shared_ptr<Texture>> m_loadMaterialTextures(const aiMaterial* mat, const aiTextureType type, const std::string& typeName, const aiScene* scene) const;
};