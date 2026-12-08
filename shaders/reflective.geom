#version 330 core

layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;

in VS_OUT {
	vec3 FragPos;
	vec3 Normal;
} gs_in[];

uniform float time;

const float MAGNITUDE = 0.4;

vec4 explode(vec4 position, vec3 normal) {
    vec3 direction = normal * ((sin(time) + 1.0) / 2.0) * MAGNITUDE; 
    return position + vec4(direction, 0.0);
}
vec3 getNormal() {
    vec3 a = vec3(gl_in[0].gl_Position) - vec3(gl_in[1].gl_Position);
    vec3 b = vec3(gl_in[2].gl_Position) - vec3(gl_in[1].gl_Position);
    return normalize(cross(a, b));
}

void main() {
    vec3 normal = getNormal();

    gl_Position = explode(gl_in[0].gl_Position, normal);
    EmitVertex();
    
    gl_Position = explode(gl_in[1].gl_Position, normal);
    EmitVertex();
    
    gl_Position = explode(gl_in[2].gl_Position, normal);
    EmitVertex();

    EndPrimitive();
}