#version 330 core

out vec4 FragColor;

in vec2 TexCoord;
in vec3 Normal;
in vec3 FragPos;

uniform sampler2D texture_diffuse1;

uniform vec3 lightPos;
uniform vec3 viewPos;

void main()
{
    vec3 color = texture(texture_diffuse1, TexCoord).rgb;

    // ambient
    vec3 ambient = 0.25 * color;

    // diffuse
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);

    float diff = max(dot(norm, lightDir), 0.0);

    vec3 diffuse = diff * color;

    // final
    vec3 result = ambient + diffuse;

    // brightness ruangan
    result *= 1.35;

    FragColor = vec4(result, 1.0);
}