#version 430 core

layout (location = 0) out vec4 FragColor;
layout (location = 1) out int Valid;
layout (location = 2) out vec4 Position;
layout (location = 3) out vec4 Normal;

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTexCoords;
in vec4 vColor;

struct Light {
    vec3 position;
    vec3 intensity;
};

uniform Light uLight;
uniform vec3 uDiffuseColor;
uniform vec3 uSpecularColor;
uniform float uShininess;
uniform vec3 uCameraPos;
uniform bool uUseVertexColor;  // 是否使用顶点颜色
uniform bool uDebugColor;      // 调试模式：直接显示颜色

void main() {
    // 临时强制测试：直接显示顶点颜色
    // 如果这样都不显示颜色，说明vColor没有正确传递
    FragColor = vec4(vColor.rgb, 1.0);
    Valid = 1;
    Position = vec4(vFragPos, 1.0);
    Normal = vec4(normalize(vNormal), 1.0);
    return;  // 暂时直接返回，跳过所有光照计算
    
    // 调试模式：直接显示顶点颜色，不计算光照
    if (uDebugColor && uUseVertexColor) {
        FragColor = vec4(vColor.rgb, 1.0);
        Valid = 1;
        Position = vec4(vFragPos, 1.0);
        Normal = vec4(normalize(vNormal), 1.0);
        return;
    }
    
    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(uLight.position - vFragPos);
    vec3 viewDir = normalize(uCameraPos - vFragPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    
    // 选择使用顶点颜色还是材质颜色
    vec3 baseColor = uUseVertexColor ? vColor.rgb : uDiffuseColor;
    
    // 增加环境光强度，避免全黑
    vec3 ambient = 0.3 * baseColor;  // 从0.1提高到0.3
    
    // Diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = diff * baseColor * uLight.intensity;
    
    // Specular (Blinn-Phong)
    float spec = pow(max(dot(normal, halfwayDir), 0.0), uShininess);
    vec3 specular = spec * uSpecularColor * uLight.intensity;
    
    // Attenuation
    float distance = length(uLight.position - vFragPos);
    float attenuation = 1.0 / (1.0 + 0.09 * distance + 0.032 * distance * distance);
    
    vec3 result = ambient + (diffuse + specular) * attenuation;
    
    FragColor = vec4(result, vColor.a);
    Valid = 1;
    Position = vec4(vFragPos, 1.0);
    Normal = vec4(normal, 1.0);
}

