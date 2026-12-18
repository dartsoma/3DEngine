#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 0) uniform UniformBufferObject
{
    mat4 model;
    mat4 view;
    mat4 proj;
    vec4 color;
    vec4 deform;
    vec4 lightDir;
    vec4 lightColor;
} ubo;

out gl_PerVertex {
    vec4 gl_Position;
};

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;

layout(location = 0) out vec2 outUV;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outColorMod;
layout(location = 3) out vec3 outViewDir;
layout(location = 4) out vec4 outLightDir;
layout(location = 5) out vec4 outLightColor;

void main()
{
    outUV = inUV;
    outColorMod = ubo.color;

    vec4 world = ubo.model * vec4(inPosition, 1.0);

    if (ubo.deform.w > 0.0)
    {
        float d = length(world.xy - ubo.deform.xy) / ubo.deform.w;
        float f = clamp(1.0 - d * d, 0.0, 1.0);
        f = f * f * (3.0 - 2.0 * f);
        vec3 wn = normalize(mat3(ubo.model) * inNormal);
        world.z -= ubo.deform.z * f * smoothstep(0.5, 0.9, wn.z);
    }

    vec4 viewPos = ubo.view * world;
    mat3 normalMat = transpose(inverse(mat3(ubo.view * ubo.model)));

    outNormal = vec4(normalize(normalMat * inNormal), 0.0);
    outViewDir = normalize(-viewPos.xyz);
    outLightDir = vec4(normalize(mat3(ubo.view) * ubo.lightDir.xyz), ubo.lightDir.w);
    outLightColor = ubo.lightColor;

    gl_Position = ubo.proj * viewPos;
}
