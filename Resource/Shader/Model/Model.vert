#version 460 core

layout (location = 0) in vec3 positions;
layout (location = 1) in vec3 normals;
layout (location = 2) in vec2 uv0;
layout (location = 3) in vec4 tangents;
layout (location = 4) in vec4 colors;
layout (location = 5) in vec2 uv1;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;
uniform float tbnSign;

out VS_OUT
{
    vec3 worldPosition;
    vec3 normal;
    vec3 tangent;
    vec3 bitangent;
    vec2 uv0;
    vec2 uv1;
    vec4 color;
} vs_out;

void main()
{
    vec4 world = model * vec4(positions, 1.0f);

    vec3 N = normalize(normalMatrix * normals);
    vec3 T = normalize(mat3(model) * tangents.xyz);

    T = normalize(T - dot(T, N) * N);
    vec3 B = cross(N, T) * tangents.w * tbnSign;

    vs_out.worldPosition = world.xyz;
    vs_out.normal = N;
    vs_out.tangent = T;
    vs_out.bitangent = B;
    vs_out.uv0 = uv0;
    vs_out.uv1 = uv1;
    vs_out.color = colors;

    gl_Position = projection * view * world;
}
