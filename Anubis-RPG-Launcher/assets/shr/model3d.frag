#version 330 core

in vec2 vTexCoord;
in vec3 vWorldPos;
in vec3 vNormal;

uniform sampler2D uTexture;
uniform bool uTextured;
uniform vec4 uTint;

uniform bool uPicking;
uniform vec3 uPickColor;

uniform sampler2D uNoise;
uniform float uNoiseStrength;	// 0 = off

uniform vec3 uSunDirection;

out vec4 fragColor;

// deeper and lighter places, the hue stays the same (like terrainWithNoise)
vec3 modelWithNoise(vec3 color, vec3 p, float strength) {
    vec2 q = p.xz + vec2(p.y * 0.7, p.y * 0.4);	// height too, so trunks are not striped
    float n1 = texture(uNoise, q / 128.0).r;
    float n2 = texture(uNoise, q / 32.0 + vec2(0.37, 0.11)).r;
    float m = smoothstep(0.3, 0.7, n1 * 0.7 + n2 * 0.3);

    float gray = dot(color, vec3(0.299, 0.587, 0.114));
    color = mix(vec3(gray), color, mix(1.0, mix(0.94, 1.17, m), strength));

    return color * mix(1.0, mix(1.06, 0.82, m), strength);
}

void main() {
    // Preserve the exact model ID color during picking.
    if (uPicking) {
        fragColor = vec4(uPickColor, 1.0);
        return;
    }

    vec4 baseColor = vec4(1.0);

    if (uTextured) {
        baseColor = texture(uTexture, vTexCoord);
    }

    fragColor = baseColor * uTint;

    if (uNoiseStrength > 0.0)
        fragColor.rgb = modelWithNoise(fragColor.rgb, vWorldPos, uNoiseStrength);

    vec3 toSun = -normalize(uSunDirection);
    float flatLight = max(toSun.y, 0.05);
    float light = max(dot(normalize(vNormal), toSun), 0.0) / flatLight;
    fragColor.rgb *= mix(0.8, 1.05, clamp(light, 0.0, 1.0));
}