#version 410 core

in vec3 Normal;

out vec4 FragColor;

uniform vec3 faceColor;
uniform vec3 lightDirection;

void main()
{
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightDirection);

    float ambient = 0.15;

    float diffuse = max(
        dot(norm, lightDir),
        0.0
    );

    vec3 result =
        (ambient + 0.85 * diffuse) * faceColor;

    FragColor = vec4(result, 1.0);
}