#version 330 core

in VS_OUT
{
	vec3 worldPos;
	vec3 normal;
	vec3 tangent;
	vec3 bitangent;
	vec2 uv0;
	vec2 uv1;
	vec4 color;
} fs_in;

out vec4 FragColor;

uniform sampler2D diffuseSampler;    // unit 0, sRGB
uniform sampler2D specularSampler;   // unit 1, R = specular strength, or packed (G rough, B metal)
uniform sampler2D normalSampler;     // unit 2
uniform sampler2D emissiveSampler;   // unit 3, sRGB
uniform sampler2D occlusionSampler;  // unit 4, R
uniform sampler2D opacitySampler;    // unit 5, R (gray mask) or A

uniform bool hasDiffuse;
uniform bool hasNormal;
uniform bool hasEmissive;
uniform bool hasOcclusion;
uniform bool hasOpacity;
uniform bool occlusionUV1;
uniform bool useVertexColor;
uniform bool doubleSided;
uniform bool usePBR;
uniform bool applyGamma;

uniform int specularMode;    // 0 none, 1 specular map, 2 packed metal/roughness
uniform int alphaMode;       // 0 opaque, 1 mask, 2 blend
uniform int opacityChannel;  // 0 = R, 3 = A

uniform vec4  baseColor;
uniform vec3  specularColor;
uniform vec3  emissiveColor;
uniform float shininess;
uniform float metallicFactor;
uniform float roughnessFactor;
uniform float alphaCutoff;
uniform float normalYSign;   // -1 for DirectX-style normal maps

// Fed by the scene (same names/types as the Mesh shaders)
uniform vec3 cameraPosition;
uniform vec3 lightPosition = vec3(0.0, 10.0, 0.0);
uniform vec4 lightColor = vec4(1.0);

// Fed by Model
uniform vec3 ambientColor = vec3(0.2);
uniform vec3 lightAttenuation = vec3(1.0, 0.022, 0.0019); // constant, linear, quadratic

void main()
{
	// ---- Base color: factor * vertex color * texture ----
	vec4 albedo = baseColor;
	if (useVertexColor) albedo *= fs_in.color;
	if (hasDiffuse)     albedo *= texture(diffuseSampler, fs_in.uv0);
	if (hasOpacity)
	{
		vec4 o = texture(opacitySampler, fs_in.uv0);
		albedo.a *= (opacityChannel == 3) ? o.a : o.r;
	}

	if (alphaMode == 1 && albedo.a < alphaCutoff) discard;
	float alpha = (alphaMode == 2) ? albedo.a : 1.0;

	// ---- Normal ----
	vec3 N = normalize(fs_in.normal);
	if (hasNormal)
	{
		vec3 t = texture(normalSampler, fs_in.uv0).xyz * 2.0 - 1.0;
		t.y *= normalYSign;
		mat3 TBN = mat3(normalize(fs_in.tangent), normalize(fs_in.bitangent), N);
		N = normalize(TBN * t);
	}
	if (doubleSided && !gl_FrontFacing) N = -N;

	// ---- Specular / PBR-ish parameters ----
	vec3  diffuseColor = albedo.rgb;
	vec3  specColor    = specularColor;
	float shin         = shininess;
	float specStrength = 1.0;

	if (usePBR)
	{
		float metal = metallicFactor;
		float rough = roughnessFactor;
		if (specularMode == 2)
		{
			vec4 mr = texture(specularSampler, fs_in.uv0);
			rough *= mr.g;
			metal *= mr.b;
		}
		rough = clamp(rough, 0.04, 1.0);
		specColor = mix(vec3(0.04), albedo.rgb, metal);
		diffuseColor *= (1.0 - metal);
		shin = clamp(2.0 / pow(rough, 4.0) - 2.0, 1.0, 512.0);
	}
	else if (specularMode == 1)
	{
		specStrength = texture(specularSampler, fs_in.uv0).r;
	}

	float ao = 1.0;
	if (hasOcclusion) ao = texture(occlusionSampler, occlusionUV1 ? fs_in.uv1 : fs_in.uv0).r;

	// ---- Blinn-Phong, one point light ----
	vec3 toLight = lightPosition - fs_in.worldPos;
	float dist = length(toLight);
	vec3 L = toLight / max(dist, 1e-4);
	vec3 V = normalize(cameraPosition - fs_in.worldPos);
	vec3 H = normalize(L + V);

	float attenuation = 1.0 / (lightAttenuation.x + lightAttenuation.y * dist + lightAttenuation.z * dist * dist);
	float ndl = max(dot(N, L), 0.0);
	float spec = (ndl > 0.0) ? pow(max(dot(N, H), 0.0), shin) : 0.0;

	vec3 emissive = emissiveColor;
	if (hasEmissive) emissive *= texture(emissiveSampler, fs_in.uv0).rgb;

	vec3 color = ambientColor * diffuseColor * ao
		+ lightColor.rgb * attenuation * (diffuseColor * ndl + specColor * specStrength * spec)
		+ emissive;

	if (applyGamma) color = pow(color, vec3(1.0 / 2.2));

	FragColor = vec4(color, alpha);
}