#version 460 core

in vec3 Normal;
in vec2 TexCoord;
in vec4 Color;

out vec4 FragColor;

uniform sampler2D albedo;
uniform int useTexture;
uniform vec3 color;

const vec3 LIGHT_DIRECTION = normalize(vec3(0.4, 1.0, 0.6));

void main()
{
    vec4 baseColor = Color * vec4(color.r, color.g, color.b, 1.0);
    if (useTexture == 1)
        baseColor *= texture(albedo, TexCoord);

    float light = 0.6 + 0.4 * max(dot(normalize(Normal), LIGHT_DIRECTION), 0.0);
    FragColor = vec4(baseColor.rgb * light, baseColor.a);
}
