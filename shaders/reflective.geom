#version 330 core

layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;

in VS_OUT {
	vec3 FragPos;
	vec3 Normal;
} gs_in[];

// override same type as in vertex-shader
out VS_OUT {
	vec3 FragPos;
	vec3 Normal;
} gs_out;

uniform float time;

vec4 explode(vec4 position, vec3 normal) {
    vec3 direction = normal * ((sin(time) + 1.0) / 2.0) * 0.4; 
    return position + vec4(direction, 0.0);
}
vec3 getClipSpaceNormal() {
    vec3 a = vec3(gl_in[0].gl_Position) - vec3(gl_in[1].gl_Position);
    vec3 b = vec3(gl_in[2].gl_Position) - vec3(gl_in[1].gl_Position);
    return normalize(cross(a, b));
}

void main() {
    vec3 clipSpaceNormal = getClipSpaceNormal();

    for (int i = 0; i < gl_in.length(); i++) {
        gl_Position = explode(gl_in[i].gl_Position, clipSpaceNormal);
        gs_out.FragPos = gs_in[i].FragPos;
        gs_out.Normal = gs_in[i].Normal;
        EmitVertex();
    }

    EndPrimitive();
}