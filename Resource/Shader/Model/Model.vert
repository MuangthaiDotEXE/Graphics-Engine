#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV0;
layout(location = 3) in vec4 aTangent;   // xyz = tangent, w = handedness
layout(location = 4) in vec4 aColor;
layout(location = 5) in vec2 aUV1;

uniform mat4 model;          // set per draw by Model
uniform mat4 cameraMatrix;   // projection * view, set by the scene (camera.Matrix(shader, "cameraMatrix"))
uniform mat3 normalMatrix;   // set per draw by Model
uniform float tbnSign;       // -1 when the model matrix mirrors (negative determinant)

out VS_OUT
{
	vec3 worldPos;
	vec3 normal;
	vec3 tangent;
	vec3 bitangent;
	vec2 uv0;
	vec2 uv1;
	vec4 color;
} vs_out;

void main()
{
	vec4 world = model * vec4(aPosition, 1.0);

	vec3 N = normalize(normalMatrix * aNormal);
	vec3 T = normalize(mat3(model) * aTangent.xyz);
	T = normalize(T - dot(T, N) * N);
	vec3 B = cross(N, T) * aTangent.w * tbnSign;

	vs_out.worldPos = world.xyz;
	vs_out.normal = N;
	vs_out.tangent = T;
	vs_out.bitangent = B;
	vs_out.uv0 = aUV0;
	vs_out.uv1 = aUV1;
	vs_out.color = aColor;

	gl_Position = cameraMatrix * world;
}