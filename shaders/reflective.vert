#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

out vec3 FragPos;
out vec3 Normal;

out VS_OUT {
	vec3 Normal;
	vec3 FragPos;
} vs_out;

layout (std140) uniform Matrices {
	mat4 projection;
	mat4 view;
};
uniform mat4 model;
uniform mat3 normalMatrix;

void main() {
	vs_out.FragPos = vec3(model * vec4(aPos, 1.0f));
	vs_out.Normal = normalMatrix * aNormal;

	gl_Position = projection * view * vec4(vs_out.FragPos, 1.0f);
	
	// increase when moving away
	//gl_PointSize = gl_Position.z;
}