#version 330 core

in vec2 fragTexCoord;

uniform sampler2D skyTexture;
uniform vec3 tint;

out vec4 FragColor;

void main()
{
    vec3 color = texture(skyTexture, fragTexCoord).rgb * tint;
    FragColor = vec4(color, 1.0);
}
