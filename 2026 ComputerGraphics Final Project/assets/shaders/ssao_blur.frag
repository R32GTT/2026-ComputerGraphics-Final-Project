#version 330 core
in vec2 vTexCoord;
uniform sampler2D uImage;
out float FragAo;

void main()
{
    vec2 texel = 1.0 / vec2(textureSize(uImage, 0));
    float sum = 0.0;
    for (int x = -2; x < 2; ++x)
    for (int y = -2; y < 2; ++y)
        sum += texture(uImage, vTexCoord + vec2(x, y) * texel).r;
    FragAo = sum / 16.0;
}