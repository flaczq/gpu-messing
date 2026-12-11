#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 2) in vec3 aNormal;
layout (location = 3) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

layout (std140) uniform Matrices {
	mat4 projection;
	mat4 view;
};
uniform mat4 model;
uniform mat3 normalMatrix;
// FIXME: hardcoded
uniform vec3 offsets[27];

void main() {
	// vec3(0.0) if not instanced
	vec3 offset = offsets[gl_InstanceID];
	FragPos = vec3(model * vec4(aPos + offset, 1.0));
	// scale fix
	Normal = normalMatrix * aNormal;
	//Normal = transpose(inverse(mat3(model))) * aNormal;
	TexCoords = aTexCoords;

	gl_Position = projection * view * vec4(FragPos, 1.0f);
}