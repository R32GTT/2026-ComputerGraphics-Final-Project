#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;

uniform vec3 uBaseColor;
uniform vec3 uCameraPosition;
uniform vec3 uLightDirection;
uniform bool uUseLighting;

out vec4 FragColor;

void main()
{
    vec3 color = uBaseColor;

    if (uUseLighting)
    {
        vec3 normal = normalize(vNormal);
        vec3 lightDirection = normalize(uLightDirection);
        vec3 viewDirection = normalize(uCameraPosition - vWorldPosition);
        vec3 halfVector = normalize(lightDirection + viewDirection);

        float diffuseFactor = max(dot(normal, lightDirection), 0.0);
        float specularFactor = pow(max(dot(normal, halfVector), 0.0), 64.0);

        vec3 skyAmbient = vec3(0.16, 0.20, 0.27);
        vec3 groundAmbient = vec3(0.055, 0.060, 0.070);
        float hemisphere = normal.y * 0.5 + 0.5;
        vec3 ambient = mix(groundAmbient, skyAmbient, hemisphere);

        vec3 sunColor = vec3(1.0, 0.94, 0.82);
        vec3 diffuse = uBaseColor * sunColor * diffuseFactor;
        vec3 specular = vec3(0.45) * specularFactor;

        float rim = pow(1.0 - max(dot(normal, viewDirection), 0.0), 3.0);
        color = ambient * uBaseColor + diffuse + specular + vec3(0.10, 0.22, 0.32) * rim;
    }

    // The default framebuffer is not configured as sRGB, so encode here.
    vec3 displayColor = pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(displayColor, 1.0);
}
