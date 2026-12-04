#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

out vec3 FragPos;
out vec3 Color;

layout (std140) uniform Matrices {
	mat4 projection;
	mat4 view;
};
uniform mat4 model;

void main() {
	FragPos = vec3(model * vec4(aPos, 1.0f));
	Color = aColor;

	//gl_Position = projection * view * vec4(FragPos, 1.0f);
	gl_Position = projection * view * vec4(FragPos.z, -FragPos.x, FragPos.y, 1.0f);
}