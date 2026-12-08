#version 330 core

struct Material {
	samplerCube cubemap;
};

in VS_OUT {
	vec3 FragPos;
	vec3 Normal;
} fs_in;

out vec4 FragColor;

uniform Material material;
uniform vec3 cameraPos;

void main() {
    vec3 norm = normalize(fs_in.Normal);
    float ratio = 1.00 / 1.52;
    vec3 I = normalize(fs_in.FragPos - cameraPos);
    vec3 R = reflect(I, norm);
    vec3 R2 = refract(I, norm, ratio);

    vec4 cubemapTexture = texture(material.cubemap, R);
    FragColor = vec4(cubemapTexture.rgb, 1.0);
    
    // different colors for both sides of the screen
    //vec2 uv = gl_FragCoord.xy / vec2(1280,768);
    //if (uv.x > 0.5) FragColor = vec4(1.0, 0.0, 1.0, 1.0);

    // different texture for back-facing sides
    //vec4 cubemapTexture2 = texture(material.cubemap, R2);
    //if (gl_FrontFacing) FragColor = vec4(cubemapTexture.rgb, 1.0);
    //else FragColor = vec4(cubemapTexture2.rgb, 1.0);

    // no z-depth test
    //gl_FragDepth = 0.0;
}