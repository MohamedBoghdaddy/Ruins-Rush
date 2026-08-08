#version 330 core

in vec3 fragNormal;
in vec3 fragPos;
in vec2 fragTexCoord;

uniform vec3 objectColor;
uniform bool useTexture;
uniform sampler2D diffuseTexture;

uniform vec3 lightDir;      // directional light, pointing FROM the light
uniform vec3 lightColor;
uniform vec3 viewPos;

out vec4 FragColor;

void main()
{
    vec3 baseColor = useTexture ? texture(diffuseTexture, fragTexCoord).rgb * objectColor : objectColor;

    vec3 norm = normalize(fragNormal);
    vec3 toLight = normalize(-lightDir);

    // Ambient
    vec3 ambient = 0.35 * lightColor;

    // Diffuse
    float diff = max(dot(norm, toLight), 0.0);
    vec3 diffuse = diff * lightColor;

    // Simple specular
    vec3 viewDir = normalize(viewPos - fragPos);
    vec3 reflectDir = reflect(-toLight, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 16.0);
    vec3 specular = 0.15 * spec * lightColor;

    vec3 result = (ambient + diffuse + specular) * baseColor;
    FragColor = vec4(result, 1.0);
}
