#pragma once

#include "graphics_types.hpp"
#include <memory>
#include <vector>

class Shader;

class Mesh {
public:
	// move
	Mesh(Mesh&& other) noexcept;
	// move assignment operator
	Mesh& operator=(Mesh&& other) noexcept;
	// block copy
	Mesh(const Mesh&) = delete;
	// block copy assignment operator
	Mesh& operator=(const Mesh&) = delete;
	Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<std::shared_ptr<Texture>> textures);
	~Mesh();

	void setHasDiffuseColor(bool hasDiffuseColor) { m_hasDiffuseColor = hasDiffuseColor; };
	void setDiffuseColor(glm::vec3 diffuseColor) { m_diffuseColor = diffuseColor; };
	void setDrawType(GLenum drawType) { m_drawType = drawType; };
	void setTextureType(GLenum textureType) { m_textureType = textureType; };

	void draw(const Shader &shader);
	void drawInstanced(const Shader &shader, int instancesNo);

private:
	unsigned int m_VAO{}, m_VBO{}, m_EBO{};

	std::vector<Vertex> m_vertices{};
	std::vector<unsigned int> m_indices{};
	std::vector<std::shared_ptr<Texture>> m_textures{};
	bool m_hasDiffuseColor{};
	glm::vec3 m_diffuseColor{};
	GLenum m_drawType{};
	GLenum m_textureType{};

	void m_setupMesh();
	void m_beforeDraw(const Shader& shader);
};