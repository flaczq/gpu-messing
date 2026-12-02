#version 330 core

struct Material {
	samplerCube cubemap;
};

out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;

uniform Material material;
uniform vec3 cameraPos;

void main() {
    float ratio = 1.00 / 1.52;
    vec3 I = normalize(FragPos - cameraPos);
    vec3 R = reflect(I, normalize(Normal));
    //vec3 R = refract(I, normalize(Normal), ratio);

    vec4 cubemapTexture = texture(material.cubemap, R);
    FragColor = vec4(cubemapTexture.rgb, 1.0);
}