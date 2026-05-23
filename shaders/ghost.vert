#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTex;

out vec3 vNormal;
out vec3 vWorldPos;
out vec2 vTex;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform float uTime;
uniform float uAmplitude;

void main() {
    vec3 pos = aPos;
    // small vertical oscillation to simulate漂浮
    pos += aNormal * (sin(uTime * 2.0 + aPos.y * 5.0) * uAmplitude);
    vec4 worldPos = uModel * vec4(pos, 1.0);
    vWorldPos = worldPos.xyz;
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vTex = aTex;
    gl_Position = uProjection * uView * worldPos;
}
