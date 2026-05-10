#version 460 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

struct MaterialProps {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

#define NUM_LIGHTS 2

uniform MaterialProps material;
uniform Light lights[NUM_LIGHTS];
uniform vec3 u_viewPos;
uniform sampler2D u_texture;
uniform int u_useTexture;

vec3 calcPointLight(Light light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);

    // Ambient
    vec3 ambient = light.ambient * material.ambient;

    // Diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = light.diffuse * diff * material.diffuse;

    // Specular (Blinn-Phong)
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), material.shininess);
    vec3 specular = light.specular * spec * material.specular;

    return (ambient + diffuse + specular) * attenuation;
}

void main()
{
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(u_viewPos - FragPos);

    vec3 result = vec3(0.0);
    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        result += calcPointLight(lights[i], norm, FragPos, viewDir);
    }

    if (u_useTexture == 1)
    {
        vec4 texColor = texture(u_texture, TexCoord);
        float brightness = clamp(length(result) / length(material.diffuse + 0.01), 0.3, 1.5);
        result = texColor.rgb * brightness;
    }

    FragColor = vec4(result, 1.0);
}
