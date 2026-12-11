#include "../configs/gl_config.hpp"
#include "../configs/log_config.hpp"
#include "../configs/math_config.hpp"
#include "../managers/resource_manager.h"
#include "graphics_types.hpp"
#include "mesh.h"
#include "model.h"
#include <algorithm>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

Model::Model(const std::string& name, const std::string& path, bool instanced, const std::vector<glm::vec3>& instancedOffsets)
	: m_name(name),
	  m_instanced(instanced),
	  m_instancedOffsets(instancedOffsets),
	  m_AABBMin(std::numeric_limits<float>::max()),
	  m_AABBMax(std::numeric_limits<float>::lowest())
{
	m_loadModel(path);
}

Model::Model(const std::string& name, std::unique_ptr<Mesh> mesh, glm::vec3 AABBMin, glm::vec3 AABBMax)
	: m_name(name),
	  m_AABBMin(AABBMin),
	  m_AABBMax(AABBMax)
{
	m_meshes.push_back(std::move(mesh));
}

Model::~Model() = default;

void Model::draw(const Shader& shader) {
	for (unsigned int i{}; i < m_meshes.size(); i++) {
		if (m_instanced) {
			m_meshes[i]->drawInstanced(shader, m_instancedOffsets.size());
		} else {
			m_meshes[i]->draw(shader);
		}
	}
}

void Model::m_loadModel(const std::string& path) {
	Assimp::Importer importer{};
	const aiScene * scene = importer.ReadFile(path,
		aiProcess_Triangulate      | // convert all primitives into triangles
		aiProcess_FlipUVs          | // flip texture Y axis
		aiProcess_GenSmoothNormals | // generate smooth normals (if missing)
		aiProcess_CalcTangentSpace | // calculate tangents
		aiProcess_GenBoundingBoxes); // generate bounding boxes
	if (!scene || !scene->mRootNode || (scene->mFlags && AI_SCENE_FLAGS_INCOMPLETE)) {
		std::cerr << "ERROR::MODEL::ASSIMP_IMPORT_FAILED: " << path << std::endl;
		return;
	}

	m_directory = path.substr(0, path.find_last_of('/'));

	m_processNode(scene->mRootNode, scene);
}

void Model::m_processNode(const aiNode* node, const aiScene* scene) {
	// process all mesh nodes (if exist)
	for (unsigned int i{}; i < node->mNumMeshes; i++) {
		aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
		std::unique_ptr<Mesh> newMesh = m_processMesh(mesh, scene);
		m_meshes.push_back(std::move(newMesh));

		glm::vec3 meshMin(mesh->mAABB.mMin.x, mesh->mAABB.mMin.y, mesh->mAABB.mMin.z);
		glm::vec3 meshMax(mesh->mAABB.mMax.x, mesh->mAABB.mMax.y, mesh->mAABB.mMax.z);
		m_AABBMin = glm::min(m_AABBMin, meshMin);
		m_AABBMax = glm::max(m_AABBMax, meshMax);
	}

	// recursive: process all nodes' children
	for (unsigned int i{}; i < node->mNumChildren; i++) {
		m_processNode(node->mChildren[i], scene);
	}
}

std::unique_ptr<Mesh> Model::m_processMesh(const aiMesh* mesh, const aiScene* scene) {
	std::vector<Vertex> vertices;
	std::vector<unsigned int> indices;
	std::vector<std::shared_ptr<Texture>> textures;
	bool hasVertexColor = false;
	bool hasDiffuseColor = false;
	glm::vec3 diffuseColor = glm::vec3(1.0f);

	// vertices
	for (unsigned int i{}; i < mesh->mNumVertices; i++) {
		Vertex vertex{};

		// Position
		vertex.Position.x = mesh->mVertices[i].x;
		vertex.Position.y = mesh->mVertices[i].y;
		vertex.Position.z = mesh->mVertices[i].z;

		// Color (if exist)
		if (mesh->HasVertexColors(0)) {
			vertex.Color.x = mesh->mColors[0][i].r;
			vertex.Color.y = mesh->mColors[0][i].g;
			vertex.Color.z = mesh->mColors[0][i].b;
			hasVertexColor = true;
		}

		// Normal
		vertex.Normal.x = mesh->mNormals[i].x;
		vertex.Normal.y = mesh->mNormals[i].y;
		vertex.Normal.z = mesh->mNormals[i].z;

		// TexCoords (if exist)
		if (mesh->HasTextureCoords(0) && mesh->GetNumUVChannels() > 0) {
			vertex.TexCoords.x = mesh->mTextureCoords[0][i].x;
			vertex.TexCoords.y = mesh->mTextureCoords[0][i].y;
		}

		// Tangent TODO

		// Bitangent TODO

		// boneIDs TODO

		// weights TODO

		vertices.push_back(vertex);
	}

	// indices
	for (unsigned int i{}; i < mesh->mNumFaces; i++) {
		aiFace face = mesh->mFaces[i];
		for (unsigned int j{}; j < face.mNumIndices; j++) {
			indices.push_back(face.mIndices[j]);
		}
	}

	// material textures/colors (if exist)
	if (mesh->mMaterialIndex >= 0) {
		aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
		// diffuse maps
		auto diffuseMaps = m_loadMaterialTextures(material, aiTextureType_DIFFUSE, "diffuse", scene);
		textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

		// specular maps
		auto specularMaps = m_loadMaterialTextures(material, aiTextureType_SPECULAR, "specular", scene);
		textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

		// no textures and no vertex colors
		if (textures.empty() && !hasVertexColor) {
			aiColor4D diffCol(1.0f);
			if (AI_SUCCESS == material->Get(AI_MATKEY_COLOR_DIFFUSE, diffCol)) {
				diffuseColor = glm::vec3(diffCol.r, diffCol.g, diffCol.b);
				hasDiffuseColor = true;
			}
		}
	}

	std::unique_ptr<Mesh> processedMesh = std::make_unique<Mesh>(vertices, indices, textures);
	processedMesh->setHasDiffuseColor(hasDiffuseColor);
	processedMesh->setDiffuseColor(diffuseColor);
	return processedMesh;
}

std::vector<std::shared_ptr<Texture>> Model::m_loadMaterialTextures(const aiMaterial* mat, const aiTextureType type, const std::string& typeName, const aiScene* scene) const {
	std::vector<std::shared_ptr<Texture>> textures;

	for (unsigned int i{}; i < mat->GetTextureCount(type); i++) {
		aiString str;
		// load texture into str
		mat->GetTexture(type, static_cast<unsigned int>(i), &str);
		std::string pathOrMem = str.C_Str();
		// unique key (with model name) for ResourceManager
		std::string fullPath = m_directory + '/' + pathOrMem;

		auto texture = ResourceManager::getInstance().getTexture(m_name, fullPath, typeName, scene);
		if (texture) {
			textures.push_back(texture);
		}
	}

	return textures;
}