#version 330 core

out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D texture_diffuse1;

void main()
{
    vec3 color = texture(texture_diffuse1, TexCoord).rgb;

    vec3 ledGlow = vec3(0.0);

    if(color.b > 0.35 && color.r < 0.2)
    {
        ledGlow = vec3(0.0, 0.3, 1.0) * 2.5;
    }

    // emissive glow putih
    color *= 4.0;

    FragColor = vec4(color, 1.0);
}