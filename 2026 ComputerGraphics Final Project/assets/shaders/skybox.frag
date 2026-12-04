#version 330 core

in vec3 vDirection;

uniform samplerCube uCubemap;

out vec4 FragColor;

void main()
{
    vec3 direction = normalize(vDirection);
    FragColor = vec4(texture(uCubemap, direction).rgb, 1.0);
}
