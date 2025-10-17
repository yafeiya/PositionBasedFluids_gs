#version 430 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec4 aColor;

out vec3 vFragPos;
out vec3 vNormal;
out vec2 vTexCoords;
out vec4 vColor;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat4 uModelTranspose;

void main() {
    vec4 worldPos = uModel * vec4(aPosition, 1.0);
    vFragPos = worldPos.xyz;
    
    // Transform normal to world space
    vNormal = mat3(uModelTranspose) * aNormal;
    
    vTexCoords = aTexCoords;
    vColor = aColor;
    
    gl_Position = uProjection * uView * worldPos;
}

