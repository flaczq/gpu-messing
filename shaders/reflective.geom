#version 330 core

layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;

in VS_OUT {
	vec3 Normal;
	vec3 FragPos;
} gs_in[];

uniform float time;

vec4 explode(vec4 position, vec3 normal) {
    float magnitude = 2.0;
    vec3 direction = normal * ((sin(time) + 1.0) / 2.0) * magnitude; 
    return position + vec4(direction, 0.0);
}

vec3 GetNormal() {
    vec3 a = vec3(gl_in[0].gl_Position) - vec3(gl_in[1].gl_Position);
    vec3 b = vec3(gl_in[2].gl_Position) - vec3(gl_in[1].gl_Position);
    return normalize(cross(a, b));
}

void main() {
    vec4 center = gl_in[1].gl_Position;
    float scale = 0.4 + 0.2 * sin(time * 3.0);

    gl_Position = center + vec4(-scale, -scale, 0.0, 0.0);
    EmitVertex();

    gl_Position = center + vec4(scale, -scale, 0.0, 0.0);
    EmitVertex();

    gl_Position = center + vec4(0.0, scale, 0.0, 0.0);
    EmitVertex();

    EndPrimitive();
}