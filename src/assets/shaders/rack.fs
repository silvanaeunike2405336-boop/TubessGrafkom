#version 330 core

out vec4 FragColor;

in vec2 TexCoord;
in vec3 Normal;
in vec3 FragPos;

uniform sampler2D texture_diffuse1;

uniform vec3 lightPos;
uniform vec3 viewPos;

uniform float time;

void main()
{
    vec3 color =
        texture(texture_diffuse1, TexCoord).rgb;

    // ambient
    vec3 ambient =
        0.3 * color;

    // diffuse
    vec3 norm =
        normalize(Normal);

    vec3 lightDir =
        normalize(lightPos - FragPos);

    float diff =
        max(dot(norm, lightDir), 0.0);

    vec3 diffuse =
        diff * color;

    // attenuation
    float distance =
        length(lightPos - FragPos);

    float attenuation =
        1.0 /
        (1.0 + 0.09 * distance
              + 0.032 * distance * distance);

    ambient *= attenuation;
    diffuse *= attenuation;

    // LED glow
    vec3 ledGlow = vec3(0.0);

    if(color.b > 0.35 && color.r < 0.2)
    {
        float blink =
            sin(time * 4.0) * 0.5 + 0.5;

        ledGlow =
            vec3(0.0, 0.5, 1.0)
            * blink
            * 2.0;
    }

    // final color
    vec3 result =
        ambient +
        diffuse +
        ledGlow;

    FragColor =
        vec4(result, 1.0);
}