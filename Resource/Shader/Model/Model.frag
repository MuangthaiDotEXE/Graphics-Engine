#version 460 core

in VS_OUT
{
    vec3 worldPosition;
    vec3 normal;
    vec3 tangent;
    vec3 bitangent;
    vec2 uv0;
    vec2 uv1;
    vec4 color;
} fs_in;

out vec4 fragColor;

uniform sampler2D diffuseSampler;
uniform sampler2D specularSampler;
uniform sampler2D normalSampler;
uniform sampler2D emissiveSampler;
uniform sampler2D occlusionSampler;

uniform bool hasDiffuse;
uniform bool hasNormal;
uniform bool hasEmissive;
uniform bool hasOcclusion;
uniform bool occlusionUV1;
uniform bool useVertexColor;
uniform bool doubleSided;
uniform bool usePBR;
uniform bool applyGamma;

uniform int specularMode;
uniform int alphaMode;

uniform vec4 baseColor;
uniform vec3 specularColor;
uniform vec3 emissiveColor;
uniform float shininess;
uniform float metallicFactor;
uniform float roughnessFactor;
uniform float alphaCutoff;
uniform float normalYSign;

uniform vec3 viewPosition;
uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform vec3 ambientColor;

void main()
{
	vec4 albedo = baseColor;
	if (useVertexColor)
	{
	    albedo *= fs_in.color;
	}
	if (hasDiffuse)
	{
	    albedo *= texture(diffuseSampler, fs_in.uv0);
	}

	if (alphaMode == 1 && albedo.a < alphaCutoff)
	{
	    discard;
	}

	float alpha = alphaMode == 2 ? albedo.a : 1.0f;

	vec3 N = normalize(fs_in.normal);
	if (hasNormal)
	{
	    vec3 t = texture(normalSampler, fs_in.uv0).xyz * 2.0f - 1.0f;
		t.y *= normalYSign;

		mat3 TBN = mat3(normalize(fs_in.tangent), normalize(fs_in.bitangent), N);
		N = normalize(TBN * t);
	}

	if (doubleSided && !gl_FrontFacing)
	{
	    N = -N;
	}

	vec3 diffuseColor = albedo.rgb;
	vec3 specColor = specularColor;
	float shin = shininess;
	float specStrength = 1.0f;

	if (usePBR)
	{
	    float metal = metallicFactor;
		float rough = roughnessFactor;

		if (specularMode == 2)
		{
		    vec4 mr = texture(specularSampler, fs_in.uv0);
			rough *= mr.g;
			rough *= mr.b;
		}

		rough = clamp(rough, 0.04f, 1.0f);
		specColor = mix(vec3(0.04f), albedo.rgb, metal);
		diffuseColor *= (1.0f - metal);
		shin = clamp(2.0f / pow(rough, 4.0f) - 2.0f, 1.0f, 512.0f);
	}
	else if (specularMode == 1)
	{
	    specStrength = texture(specularSampler, fs_in.uv0).r;
	}

	float ao = 1.0f;
	if (hasOcclusion)
	{
	    ao = texture(occlusionSampler, occlusionUV1 ? fs_in.uv1 : fs_in.uv0).r;
	}

	vec3 L = normalize(lightDirection);
	vec3 V = normalize(viewPosition - fs_in.worldPosition);
	vec3 H = normalize(L + V);

	float ndl = max(dot(N, L), 0.0f);
	float spec = ndl > 0.0f ? pow(max(dot(N, H), 0.0f), shin) : 0.0f;

	vec3 emissive = emissiveColor;
	if (hasEmissive)
	{
	    emissive *= texture(emissiveSampler, fs_in.uv0).rgb;
	}

	vec3 color = ambientColor * diffuseColor * ao + lightColor * (diffuseColor * ndl + specColor * specStrength * spec) + emissive;

	if (applyGamma)
	{
	    color = pow(color, vec3(1.0f / 2.2f));
	}

	fragColor = vec4(color, alpha);
}
