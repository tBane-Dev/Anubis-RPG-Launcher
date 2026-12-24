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

uniform bool uHaveShadows;
uniform mat4 uLightViewProjection;
uniform sampler2D uShadowMap;
uniform float uShadowStrength;	// 0 = no shadows, 1 = black shadows
uniform int uShadowSamples;		// 1 = one sample, 3 = 3x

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

// 0 = lit, 1 = fully in shadow (like terrain3D.frag)
float shadowAmount(vec4 lightPos) {
    vec3 p = lightPos.xyz / lightPos.w * 0.5 + 0.5;

    if (p.x <= 0.0 || p.x >= 1.0 || p.y <= 0.0 || p.y >= 1.0 || p.z >= 1.0)
        return 0.0;

    float bias = 0.0005;

    if (uShadowSamples <= 1)
        return (p.z - bias > texture(uShadowMap, p.xy).r) ? 1.0 : 0.0;

    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float shadow = 0.0;

    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++)
            shadow += (p.z - bias > texture(uShadowMap, p.xy + vec2(x, y) * texel).r) ? 1.0 : 0.0;

    return shadow / 9.0;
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
    float light = clamp(max(dot(normalize(vNormal), toSun), 0.0) / flatLight, 0.0, 1.0);
    float shadow = 0.0;

    if (uHaveShadows)
        shadow = shadowAmount(uLightViewProjection * vec4(vWorldPos, 1.0));

    // the shadow is not darker than the side without the sun
    light = min(light, 1.0 - shadow);
    fragColor.rgb *= mix(0.8, 1.1, light);
}