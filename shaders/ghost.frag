#version 330 core
in vec3 vNormal;
in vec3 vWorldPos;
in vec2 vTex;

out vec4 FragColor;

uniform vec3 uCameraPos;
uniform float uTime;
uniform float uAlpha;
uniform float uRimPower;
uniform vec3 uRimColor;
uniform float uPulseSpeed;
uniform sampler2D uTexture;
uniform bool uHasTexture;

void main() {
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uCameraPos - vWorldPos);

    // base color (ghostly bluish) or sampled from texture (ignore texture alpha to avoid holes)
    vec3 base = vec3(0.2, 0.6, 0.9);
    if (uHasTexture) {
        base = texture(uTexture, vTex).rgb;
    }

    // Fresnel / rim term
    float rim = pow(1.0 - max(0.0, dot(N, V)), uRimPower);

    // pulsing alpha using time + simple noise via sin
    float pulse = 0.5 + 0.5 * sin(uTime * uPulseSpeed + vWorldPos.y * 5.0);
    float alpha = clamp(uAlpha * pulse, 0.0, 1.0);

    vec3 color = base * (1.0 - rim) + uRimColor * rim * 1.5;

    // always control final alpha by uniform pulse (ignore texture alpha channel so ghost isn't 'cut out')
    FragColor = vec4(color, alpha);
}
