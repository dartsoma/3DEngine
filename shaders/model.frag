#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 inUV;
layout(location = 1) in vec4 inNormal;
layout(location = 2) in vec4 inColorMod;
layout(location = 3) in vec3 inViewDir;
layout(location = 4) in vec4 inLightDir;
layout(location = 5) in vec4 inLightColor;

layout(location = 0) out vec4 outColor;

void main()
{
    vec4 tex = texture(texSampler, inUV);
    vec3 base = tex.rgb * inColorMod.rgb;

    // cel shading rings (pulled from shader toy)
    // the shadow goes from  opque / mid / lit, with tinted edges

    vec3 N = normalize(inNormal.xyz);
    vec3 V = normalize(inViewDir);
    vec3 L = normalize(inLightDir.xyz);
    float ambient = inLightDir.w;

    float ndl = dot(N, L);
    float aa = fwidth(ndl) + 0.001;
    float s1 = smoothstep(0.0 - aa, 0.0 + aa, ndl);
    float s2 = smoothstep(0.5 - aa, 0.5 + aa, ndl);
    float lit = mix(0.0, 0.55, s1);
    lit = mix(lit, 1.0, s2);

    vec3 shadowTint = vec3(0.55, 0.6, 0.95);
    vec3 light = mix(shadowTint * ambient, inLightColor.rgb, lit);
    vec3 col = base * light;

    vec3 H = normalize(L + V);
    float nh = pow(max(dot(N, H), 0.0), 64.0);
    col += inLightColor.rgb * smoothstep(0.45, 0.55, nh) * 0.35 * s1;

    // rim light
    float rim = pow(1.0 - max(dot(N, V), 0.0), 3.0);
    col += inLightColor.rgb * smoothstep(0.55, 0.65, rim) * inLightColor.w * s1;

    float edge = smoothstep(0.2, 0.3, max(dot(N, V), 0.0));
    col = mix(vec3(0.04), col, edge);

    outColor = vec4(col, tex.a * inColorMod.a);
}
