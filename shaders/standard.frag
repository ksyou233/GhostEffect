#version 330 core
in vec3 vNormal;
in vec3 vWorldPos;
in vec2 vTex;

out vec4 FragColor;

uniform vec3 uCameraPos;
uniform sampler2D uTexture;
uniform bool uHasTexture;

void main() {
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 L = normalize(vec3(0.5, 1.0, 0.3));
    float diff = max(dot(N, L), 0.0);
    vec3 baseColor = vec3(0.7, 0.6, 0.55);
    if (uHasTexture) {
        baseColor = texture(uTexture, vTex).rgb;
    }
    vec3 diffuse = baseColor * diff;
    vec3 ambient = vec3(0.15) * baseColor;
    vec3 color = ambient + diffuse;
    FragColor = vec4(color, 1.0);
}
