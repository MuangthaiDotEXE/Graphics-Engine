#include "Model.h"

namespace
{
	std::string Lower(std::string string)
	{
		std::transform(string.begin(), string.end(), string.begin(), [](unsigned char c)
			{
				return static_cast<char>(std::tolower(c));
			}
		);

		return string;
	}

	bool StartsWith(const std::string& string, const std::string& prefix)
	{
		return string.size() >= prefix.size() && string.compare(0, prefix.size(), prefix) == 0;
	}

	bool EndsWith(const std::string& string, const std::string& suffix)
	{
		return string.size() >= suffix.size() && string.compare(string.size() - suffix.size(), suffix.size(), suffix) == 0;
	}

	std::string Trim(const std::string& string)
	{
		const size_t first = string.find_first_not_of(" \t\r\n");
		if (first == std::string::npos)
		{
			return {};
		}

		const size_t last = string.find_last_not_of(" \t\r\n");
		return string.substr(first, last - first + 1);
	}

	bool IsImageExtension(const std::string& lowerExtension)
	{
		return lowerExtension == ".png" || lowerExtension == ".jpg" || lowerExtension == ".jpeg" || lowerExtension == ".tga" || lowerExtension == ".bmp";
	}

	glm::mat4 ToGLM(const aiMatrix4x4& matrix)
	{
		return glm::mat4(
			matrix.a1, matrix.b1, matrix.c1, matrix.d1,
			matrix.a2, matrix.b2, matrix.c2, matrix.d2,
			matrix.a3, matrix.b3, matrix.c3, matrix.d3,
			matrix.a4, matrix.b4, matrix.c4, matrix.d4
		);
	}

	GLint ToGLWrap(aiTextureMapMode mode, bool colorMap)
	{
		switch (mode)
		{
		case aiTextureMapMode_Mirror: return GL_MIRRORED_REPEAT;
		case aiTextureMapMode_Clamp: return GL_CLAMP_TO_EDGE;
		case aiTextureMapMode_Decal: return colorMap ? GL_CLAMP_TO_BORDER : GL_CLAMP_TO_EDGE;
		default: return GL_REPEAT;
		}
	}

	int ParseLodLevel(const std::string& lowerName)
	{
		const size_t position = lowerName.rfind("_lod");
		if (position == std::string::npos)
		{
			return -1;
		}

		size_t i = position + 4;
		if (i >= lowerName.size() || !std::isdigit(static_cast<unsigned char>(lowerName[i])))
		{
			return -1;
		}

		int level = 0;
		while (i < lowerName.size() && std::isdigit(static_cast<unsigned char>(lowerName[i])))
		{
			level = level * 10 + (lowerName[i] - '0');
			++i;
		}

		return level;
	}

	std::vector<Vertex>& EmptyVertices()
	{
		static std::vector<Vertex> vertices;
		return vertices;
	}

	std::vector<GLuint>& EmptyIndices()
	{
		static std::vector<GLuint> indices;
		return indices;
	}
}

Engine::ModelTexture::~ModelTexture()
{
	if (id != 0)
	{
		glDeleteTextures(1, &id);
	}
}

Engine::Model::Model(const std::string& path, const ModelImportOptions& options, const std::string& vertexShader, const std::string& fragmentShader)
	: Mesh(vertexShader, fragmentShader, EmptyVertices(), EmptyIndices(), std::nullopt, std::nullopt), options(options), filePath(path)
{
	name = std::filesystem::path(path).stem().string();
	Initialize();
}

void Engine::Model::Initialize()
{
	CacheUniforms();
	Load();
}

void Engine::Model::CacheUniforms()
{
	shader.Activate();

	auto location = [this](const char* n)
		{
			return glGetUniformLocation(shader.programID, n);
		};

	uniform.model = location("model");
	uniform.cameraMatrix = location("cameraMatrix");
	uniform.normalMatrix = location("normalMatrix");
	uniform.tbnSign = location("tbnSign");
	uniform.cameraPosition = location("cameraPosition");
	uniform.lightPosition = location("lightPosition");
	uniform.lightColor = location("lightColor");
	uniform.ambientColor = location("ambientColor");
	uniform.lightAttenuation = location("lightAttenuation");
	uniform.applyGamma = location("applyGamma");
	uniform.baseColor = location("baseColor");
	uniform.specularColor = location("specularColor");
	uniform.emissiveColor = location("emissiveColor");
	uniform.shininess = location("shininess");
	uniform.metallic = location("metallicFactor");
	uniform.roughness = location("roughnessFactor");
	uniform.alphaCutoff = location("alphaCutoff");
	uniform.alphaMode = location("alphaMode");
	uniform.usePBR = location("usePBR");
	uniform.specularMode = location("specularMode");
	uniform.doubleSided = location("doubleSided");
	uniform.useVertexColor = location("useVertexColor");
	uniform.normalYSign = location("normalYSign");
	uniform.occlusionUV1 = location("occlusionUV1");
	uniform.opacityChannel = location("opacityChannel");
	uniform.hasDiffuse = location("hasDiffuse");
	uniform.hasNormal = location("hasNormal");
	uniform.hasEmissive = location("hasEmissive");
	uniform.hasOcclusion = location("hasOcclusion");
	uniform.hasOpacity = location("hasOpacity");
	uniform.diffuseSampler = location("diffuseSampler");
	uniform.specularSampler = location("specularSampler");
	uniform.normalSampler = location("normalSampler");
	uniform.emissiveSampler = location("emissiveSampler");
	uniform.occlusionSampler = location("occlusionSampler");
	uniform.opacitySampler = location("opacitySampler");

	glUniform1i(uniform.diffuseSampler, 0);
	glUniform1i(uniform.specularSampler, 1);
	glUniform1i(uniform.normalSampler, 2);
	glUniform1i(uniform.emissiveSampler, 3);
	glUniform1i(uniform.occlusionSampler, 4);
	glUniform1i(uniform.opacitySampler, 5);
}

void Engine::Model::Load()
{
	if (!std::filesystem::exists(filePath))
	{
		Core::Log::Error("Engine", "Model", std::format("File not found: '{}'", filePath));
		return;
	}

	directory = std::filesystem::path(filePath).parent_path();
	const std::string extension = Lower(std::filesystem::path(filePath).extension().string());
	isGLTF = extension == ".gltf" || extension == ".glb";

	if (extension == ".obj")
	{
		CheckObjMaterialLibrary();
	}

	Assimp::Importer importer;
	importer.SetPropertyFloat(AI_CONFIG_PP_GSN_MAX_SMOOTHING_ANGLE, options.smoothingAngle);
	importer.SetPropertyInteger(AI_CONFIG_PP_SBP_REMOVE, aiPrimitiveType_POINT | aiPrimitiveType_LINE);
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);
#ifdef AI_CONFIG_FBX_CONVERT_TO_M
	importer.SetPropertyBool(AI_CONFIG_FBX_CONVERT_TO_M, true);
#endif

	unsigned flags =
		aiProcess_Triangulate |
		aiProcess_JoinIdenticalVertices |
		aiProcess_GenSmoothNormals |
		aiProcess_CalcTangentSpace |
		aiProcess_FindDegenerates |
		aiProcess_FindInvalidData |
		aiProcess_SortByPType |
		aiProcess_GenUVCoords |
		aiProcess_TransformUVCoords |
		aiProcess_RemoveRedundantMaterials |
		aiProcess_ImproveCacheLocality;

	if (options.flipUVs)
	{
		flags |= aiProcess_FlipUVs;
	}

	const aiScene* scene = importer.ReadFile(filePath, flags);
	if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
	{
		Core::Log::Error("Engine", "Model", std::format("Failed to import '{}': {}", filePath, importer.GetErrorString()));
		return;
	}

	materials.assign(std::max(1u, scene->mNumMaterials), Material{});
	aiToGpu.assign(scene->mNumMeshes, -1);
	importMatrix = ComputeImportMatrix(scene);

	ProcessNode(scene, scene->mRootNode, glm::mat4(1.0f));

	if (!anyTextureRequested && !meshes.empty())
	{
		currentMaterial = "(all)";
		ReportIssue("", "no material references a texture and none could be found by name in the model's folder (for OBJ: the .mtl needs map_Kd lines, or name the images after the materials)");
	}

	glm::vec3 minB(std::numeric_limits<float>::max());
	glm::vec3 maxB(std::numeric_limits<float>::lowest());

	auto computeBounds = [&]()
		{
			minB = glm::vec3(std::numeric_limits<float>::max());
			maxB = glm::vec3(std::numeric_limits<float>::lowest());

			for (DrawItem& item : drawItems)
			{
				const GPUMesh& mesh = *meshes[item.mesh];
				const glm::vec3 low = mesh.boundsMin, high = mesh.boundsMax;

				for (int i = 0; i < 8; ++i)
				{
					const glm::vec3 corner(i & 1 ? high.x : low.x, i & 2 ? high.y : low.y, i & 4 ? high.z : low.z);
					const glm::vec3 p = glm::vec3(item.matrix * glm::vec4(corner, 1.0f));

					minB = glm::min(minB, p);
					maxB = glm::max(maxB, p);
				}

				item.localCenter = glm::vec3(item.matrix * glm::vec4((low + high) * 0.5f, 1.0f));
			}
		};

	computeBounds();

	if (!drawItems.empty() && (options.fitSize > 0.0f || options.centerXZ || options.placeOnGround))
	{
		const glm::vec3 size = maxB - minB;
		const glm::vec3 center = (minB + maxB) * 0.5f;

		float s = 1.0f;
		if (options.fitSize > 0.0f)
		{
			const float largest = std::max({ size.x, size.y, size.z });
			if (largest > 0.0f)
			{
				s = options.fitSize / largest;
			}
		}

		glm::vec3 offset(0.0f);
		if (options.centerXZ)
		{
			offset.x = -center.x * s;
			offset.z = -center.z * s;
		}
		if (options.placeOnGround)
		{
			offset.y = -minB.y * s;
		}

		const glm::mat4 fix = glm::translate(glm::mat4(1.0f), offset) * glm::scale(glm::mat4(1.0f), glm::vec3(s));
		for (DrawItem& item : drawItems)
		{
			item.matrix = fix * item.matrix;
		}

		computeBounds();
	}

	if (!drawItems.empty())
	{
		boundsMin = minB;
		boundsMax = maxB;
	}

	for (size_t i = 0; i < drawItems.size(); ++i)
	{
		const Material& material = materials[meshes[drawItems[i].mesh]->material];
		(material.alphaMode == AlphaMode::Blend ? blendOrder : opaqueOrder).emplace_back(i);
	}

	std::stable_sort(opaqueOrder.begin(), opaqueOrder.end(), [this](size_t a, size_t b)
		{
			const GPUMesh& meshA = *meshes[drawItems[a].mesh];
			const GPUMesh& meshB = *meshes[drawItems[b].mesh];

			return meshA.material != meshB.material ? meshA.material < meshB.material : drawItems[a].mesh < drawItems[b].mesh;
		}
	);

	aiToGpu.clear();
	loaded = !drawItems.empty();

	if (!textureIssues.empty())
	{
		Core::Log::Warn("Engine", "Model", std::format("'{}': {} texture problem(s). Use GetTextureIssues() / GetMaterialReport() for details", filePath, textureIssues.size()));
	}

	if (!loaded)
	{
		Core::Log::Warn("Engine", "Model", std::format("'{}' imported but contains no renderable triangle meshes", filePath));
	}
}

void Engine::Model::ProcessNode(const aiScene* scene, const aiNode* node, const glm::mat4& parent)
{
	if (IsSkippedNode(node->mName.C_Str()))
	{
		return;
	}

	const glm::mat4 global = parent * ToGLM(node->mTransformation);

	for (unsigned i = 0; i < node->mNumMeshes; ++i)
	{
		const unsigned meshIndex = node->mMeshes[i];
		const aiMesh* source = scene->mMeshes[meshIndex];

		if (IsSkippedNode(source->mName.C_Str()))
		{
			continue;
		}

		if (aiToGpu[meshIndex] == -1)
		{
			std::unique_ptr<GPUMesh> gpu = BuildMesh(scene, source);

			if (gpu)
			{
				aiToGpu[meshIndex] = static_cast<int>(meshes.size());
				meshes.emplace_back(std::move(gpu));
			}
			else
			{
				aiToGpu[meshIndex] = -2;
			}
		}

		if (aiToGpu[meshIndex] < 0)
		{
			continue;
		}

		DrawItem item;
		item.mesh = aiToGpu[meshIndex];
		item.matrix = importMatrix * global;
		drawItems.emplace_back(item);
	}

	for (unsigned i = 0; i < node->mNumChildren; ++i)
	{
		ProcessNode(scene, node->mChildren[i], global);
	}
}

glm::mat4 Engine::Model::ComputeImportMatrix(const aiScene* scene) const
{
	glm::mat4 matrix = glm::scale(glm::mat4(1.0f), glm::vec3(options.scale));

	int axis = 1;
	int sign = 1;

	switch (options.upAxis)
	{
	case UpAxis::X: axis = 0; break;
	case UpAxis::Y: axis = 1; break;
	case UpAxis::Z: axis = 2; break;
	case UpAxis::Auto:
		if (!isGLTF && scene->mMetaData)
		{
			scene->mMetaData->Get(std::string("UpAxis"), axis);
			scene->mMetaData->Get(std::string("UpAxisSign"), sign);
			if (sign == 0)
			{
				sign = 1;
			}
		}

		break;
	}

	if (axis == 2)
	{
		matrix = glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f * sign), glm::vec3(1, 0, 0)) * matrix;
	}
	else if (axis == 0)
	{
		matrix = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f * sign), glm::vec3(0, 0, 1)) * matrix;
	}
	else if (sign < 0)
	{
		matrix = glm::rotate(glm::mat4(1.0f), glm::radians(180.0f), glm::vec3(1, 0, 0)) * matrix;
	}

	return matrix;
}

bool Engine::Model::IsSkippedNode(const std::string& rawName) const
{
	if (rawName.empty())
	{
		return false;
	}

	const std::string name = Lower(rawName);

	if (options.skipCollisionMeshes)
	{
		for (const char* prefix : { "ucx_", "ubx_", "ucp_", "usp_", "mcdcx_" })
		{
			if (StartsWith(name, prefix))
			{
				return true;
			}
		}

		for (const char* suffix : { "-colonly", "-convcolonly", "-navmesh", "-occ", "-noimp", "_collision", "_collider" })
		{
			if (EndsWith(name, suffix))
			{
				return true;
			}
		}
	}

	if (options.lodLevel >= 0)
	{
		const int lod = ParseLodLevel(name);

		if (lod >= 0 && lod != options.lodLevel)
		{
			return true;
		}
	}

	return false;
}

void Engine::Model::EnsureMaterial(const aiScene* scene, unsigned index)
{
	Material& material = materials[index];
	if (material.loaded)
	{
		return;
	}
	material.loaded = true;

	if (index < scene->mNumMaterials)
	{
		LoadMaterial(scene, scene->mMaterials[index], material);
	}
	else
	{
		material.name = "Default";
		material.baseColor = glm::vec4(0.8f, 0.8f, 0.8f, 1.0f);
	}
}

void Engine::Model::LoadMaterial(const aiScene* scene, const aiMaterial* source, Material& material)
{
	aiString string;
	if (source->Get(AI_MATKEY_NAME, string) == AI_SUCCESS)
	{
		material.name = string.C_Str();
	}
	currentMaterial = material.name.empty() ? "(unnamed)" : material.name;

	aiColor4D color;
	if (source->Get(AI_MATKEY_BASE_COLOR, color) == AI_SUCCESS || source->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
	{
		material.baseColor = glm::vec4(color.r, color.g, color.b, color.a);
	}
	else
	{
		material.baseColor = glm::vec4(0.8f, 0.8f, 0.8f, 1.0f);
	}

	if (source->Get(AI_MATKEY_COLOR_SPECULAR, color) == AI_SUCCESS)
	{
		material.specularColor = glm::vec3(color.r, color.g, color.b);
	}
	if (source->Get(AI_MATKEY_COLOR_EMISSIVE, color) == AI_SUCCESS)
	{
		material.emissiveColor = glm::vec3(color.r, color.g, color.b);
	}

	float f = 0.0f;
	if (source->Get(AI_MATKEY_SHININESS, f) == AI_SUCCESS)
	{
		material.shininess = glm::clamp(f, 1.0f, 512.0f);
	}

	float metallic = 0.0f, roughness = 1.0f;
	const bool hasMetallic = source->Get(AI_MATKEY_METALLIC_FACTOR, metallic) == AI_SUCCESS;
	const bool hasRoughness = source->Get(AI_MATKEY_ROUGHNESS_FACTOR, roughness) == AI_SUCCESS;
	material.metallic = metallic;
	material.roughness = roughness;

	int twoSided = 0;
	if (source->Get(AI_MATKEY_TWOSIDED, twoSided) == AI_SUCCESS)
	{
		material.doubleSided = twoSided != 0;
	}

	unsigned uv = 0;

	material.diffuse = FindTexture(scene, source, { aiTextureType_BASE_COLOR, aiTextureType_DIFFUSE }, true);

	if (material.diffuse && glm::length(glm::vec3(material.baseColor)) < 1e-4f)
	{
		material.baseColor = glm::vec4(1.0f, 1.0f, 1.0f, material.baseColor.a);
	}

	if (options.treatHeightAsNormal)
	{
		material.normal = FindTexture(scene, source, { aiTextureType_NORMALS, aiTextureType_NORMAL_CAMERA, aiTextureType_HEIGHT }, false);
	}
	else
	{
		material.normal = FindTexture(scene, source, { aiTextureType_NORMALS, aiTextureType_NORMAL_CAMERA }, false);
	}

	material.emissive = FindTexture(scene, source, { aiTextureType_EMISSIVE, aiTextureType_EMISSION_COLOR }, true);
	material.occlusion = FindTexture(scene, source, { aiTextureType_AMBIENT_OCCLUSION, aiTextureType_LIGHTMAP }, false, &uv);
	material.occlusionUV1 = (uv == 1);

	if (material.emissive && glm::length(material.emissiveColor) == 0.0f)
	{
		material.emissiveColor = glm::vec3(1.0f);
	}

	std::shared_ptr<ModelTexture> specularMap = FindTexture(scene, source, { aiTextureType_SPECULAR }, false);
	std::shared_ptr<ModelTexture> packed = FindTexture(scene, source, { aiTextureType_METALNESS, aiTextureType_DIFFUSE_ROUGHNESS }, false);
	if (!packed && isGLTF)
	{
		packed = FindTexture(scene, source, { aiTextureType_UNKNOWN }, false);
	}

	if (packed || hasMetallic || hasRoughness)
	{
		material.usePBR = true;
		material.specularMode = packed ? 2 : 0;
		material.specular = packed;
		material.shininess = glm::clamp(2.0f / std::pow(glm::clamp(material.roughness, 0.04f, 1.0f), 4.0f) - 2.0f, 1.0f, 512.0f);
	}
	else if (specularMap)
	{
		material.specularMode = 1;
		material.specular = specularMap;
	}
	else if (std::shared_ptr<ModelTexture> gloss = FindTexture(scene, source, { aiTextureType_SHININESS }, false))
	{
		material.specularMode = 1;
		material.specular = gloss;
	}

	if (material.specularMode == 1 && glm::length(material.specularColor) == 0.0f)
	{
		material.specularColor = glm::vec3(1.0f);
	}

	material.alphaMode = AlphaMode::Opaque;
	float opacity = 1.0f;
	if (source->Get(AI_MATKEY_OPACITY, opacity) == AI_SUCCESS && opacity > 0.0f && opacity < 1.0f)
	{
		material.baseColor.a *= opacity;
		material.alphaMode = AlphaMode::Blend;
	}

	std::shared_ptr<ModelTexture> opacityMap = FindTexture(scene, source, { aiTextureType_OPACITY }, false);
	if (opacityMap && !(opacityMap->channels == 4 && material.diffuse && material.diffuse->channels == 4))
	{
		material.opacity = opacityMap;
		material.opacityChannel = opacityMap->channels == 4 ? 3 : 0;

		if (material.alphaMode == AlphaMode::Opaque)
		{
			material.alphaMode = AlphaMode::Mask;
			material.alphaCutoff = 0.5f;
		}
	}

	std::string discovered;
	if (options.autoDiscoverTextures)
	{
		auto discover = [&](TextureSlot textureSlot, bool srgb, std::shared_ptr<ModelTexture>& target, const char* label)
			{
				if (target)
				{
					return false;
				}

				const std::filesystem::path found = DiscoverTexture(material.name, textureSlot);
				if (found.empty())
				{
					return false;
				}

				target = LoadTexture(scene, found.string(), srgb, GL_REPEAT, GL_REPEAT);
				if (!target)
				{
					return false;
				}

				discovered += std::format(" [auto {}: {}]", label, found.filename().string());
				anyTextureRequested = true;
				return true;
			};

		if (discover(TextureSlot::Diffuse, true, material.diffuse, "diffuse") && glm::length(glm::vec3(material.baseColor)) < 1e-4f)
		{
			material.baseColor = glm::vec4(1.0f, 1.0f, 1.0f, material.baseColor.a);
		}

		discover(TextureSlot::Normal, false, material.normal, "normal");

		if (!material.usePBR && !material.specular && discover(TextureSlot::Specular, false, material.specular, "specular"))
		{
			material.specularMode = 1;
			if (glm::length(material.specularColor) == 0.0f)
			{
				material.specularColor = glm::vec3(1.0f);
			}
		}

		if (discover(TextureSlot::Emissive, true, material.emissive, "emissive") && glm::length(material.emissiveColor) == 0.0f)
		{
			material.emissiveColor = glm::vec3(1.0f);
		}

		discover(TextureSlot::Occlusion, false, material.occlusion, "occlusion");
	}

	auto wanted = [&](std::initializer_list<aiTextureType> types)
		{
			for (aiTextureType type : types)
			{
				if (source->GetTextureCount(type) > 0)
				{
					return true;
				}
			}

			return false;
		};
	auto slot = [](const char* label, bool isWanted, bool found)
		{
			return std::format("{}: {}", label, found ? "ok" : isWanted ? "MISSING" : "not specified");
		};

	const bool diffuseWanted = wanted({ aiTextureType_BASE_COLOR, aiTextureType_DIFFUSE });
	const bool specularWanted = wanted({ aiTextureType_SPECULAR, aiTextureType_SHININESS, aiTextureType_METALNESS, aiTextureType_DIFFUSE_ROUGHNESS });
	const bool normalWanted = wanted({ aiTextureType_NORMALS, aiTextureType_NORMAL_CAMERA });
	const bool heightWanted = wanted({ aiTextureType_HEIGHT });
	const bool emissiveWanted = wanted({ aiTextureType_EMISSIVE, aiTextureType_EMISSION_COLOR });
	const bool occlusionWanted = wanted({ aiTextureType_AMBIENT_OCCLUSION, aiTextureType_LIGHTMAP });
	const bool opacityWanted = wanted({ aiTextureType_OPACITY });

	anyTextureRequested = anyTextureRequested || diffuseWanted || specularWanted || normalWanted || heightWanted || emissiveWanted || occlusionWanted || opacityWanted;

	const std::string normalStatus = material.normal ? "normal: ok" : normalWanted ? "normal: MISSING" : heightWanted ? "normal: bump/height map ignored (not a normal map)" : "normal: not specified";
	material.report = std::format("{} | {} | {} | {} | {} | {}",
		slot("diffuse", diffuseWanted, material.diffuse != nullptr),
		slot("specular", specularWanted, material.specular != nullptr),
		normalStatus,
		slot("emissive", emissiveWanted, material.emissive != nullptr),
		slot("occlusion", occlusionWanted, material.occlusion != nullptr),
		slot("opacity", opacityWanted, opacityMap != nullptr));
	material.report += discovered;

	if (diffuseWanted && !material.diffuse && options.highlightMissingTextures)
	{
		material.baseColor = glm::vec4(1.0f, 0.0f, 1.0f, material.baseColor.a);
	}

#ifdef AI_MATKEY_GLTF_ALPHAMODE
	aiString alphaMode;
	if (source->Get(AI_MATKEY_GLTF_ALPHAMODE, alphaMode) == AI_SUCCESS)
	{
		const std::string mode = alphaMode.C_Str();
		if (mode == "MASK")
		{
			material.alphaMode = AlphaMode::Mask;
			float cutoff = 0.5f;
			if (source->Get(AI_MATKEY_GLTF_ALPHACUTOFF, cutoff) == AI_SUCCESS)
			{
				material.alphaCutoff = cutoff;
			}
		}
		else if (mode == "BLEND")
		{
			material.alphaMode = AlphaMode::Blend;
		}
		else
		{
			material.alphaMode = AlphaMode::Opaque;
		}
	}
	else
#endif
		if (material.alphaMode == AlphaMode::Opaque && material.diffuse && material.diffuse->hasTransparency)
		{
			material.alphaMode = AlphaMode::Mask;
			material.alphaCutoff = 0.5f;
		}
}

std::unique_ptr<Engine::Model::GPUMesh> Engine::Model::BuildMesh(const aiScene* scene, const aiMesh* mesh)
{
	if (mesh->mNumVertices == 0 || mesh->mNumFaces == 0 || !(mesh->mPrimitiveTypes & aiPrimitiveType_TRIANGLE))
	{
		return nullptr;
	}

	std::vector<ModelVertex> vertices(mesh->mNumVertices);
	std::vector<GLuint> indices;
	indices.reserve(static_cast<size_t>(mesh->mNumFaces) * 3);

	const bool hasColors = mesh->HasVertexColors(0);
	glm::vec3 minB(std::numeric_limits<float>::max());
	glm::vec3 maxB(std::numeric_limits<float>::lowest());

	for (unsigned i = 0; i < mesh->mNumVertices; ++i)
	{
		ModelVertex& vertex = vertices[i];

		vertex.position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
		vertex.normal = mesh->HasNormals() ? glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z) : glm::vec3(0.0f, 1.0f, 0.0f);
		vertex.uv0 = mesh->HasTextureCoords(0) ? glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y) : glm::vec2(0.0f);
		vertex.uv1 = mesh->HasTextureCoords(1) ? glm::vec2(mesh->mTextureCoords[1][i].x, mesh->mTextureCoords[1][i].y) : vertex.uv0;
		vertex.color = hasColors ? glm::vec4(mesh->mColors[0][i].r, mesh->mColors[0][i].g, mesh->mColors[0][i].b, mesh->mColors[0][i].a) : glm::vec4(1.0f);

		if (mesh->HasTangentsAndBitangents())
		{
			const glm::vec3 t(mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z);
			const glm::vec3 b(mesh->mBitangents[i].x, mesh->mBitangents[i].y, mesh->mBitangents[i].z);
			const float w = glm::dot(glm::cross(vertex.normal, t), b) < 0.0f ? -1.0f : 1.0f;

			vertex.tangent = glm::vec4(t, w);
		}
		else
		{
			vertex.tangent = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
		}

		minB = glm::min(minB, vertex.position);
		maxB = glm::max(maxB, vertex.position);
	}

	for (unsigned f = 0; f < mesh->mNumFaces; ++f)
	{
		const aiFace& face = mesh->mFaces[f];
		if (face.mNumIndices != 3)
		{
			continue;
		}

		indices.emplace_back(face.mIndices[0]);
		indices.emplace_back(face.mIndices[1]);
		indices.emplace_back(face.mIndices[2]);
	}

	if (indices.empty())
	{
		return nullptr;
	}

	bool flip = false;
	if (options.autoFixWinding && mesh->HasNormals())
	{
		size_t wrong = 0, total = 0;
		for (size_t i = 0; i + 2 < indices.size(); i += 3)
		{
			const glm::vec3& position0 = vertices[indices[i]].position;
			const glm::vec3& position1 = vertices[indices[i + 1]].position;
			const glm::vec3& position2 = vertices[indices[i + 2]].position;
			const glm::vec3 faceNormal = glm::cross(position1 - position0, position2 - position0);
			const glm::vec3 averageNormal = vertices[indices[i]].normal + vertices[indices[i + 1]].normal + vertices[indices[i + 2]].normal;
			const float d = glm::dot(faceNormal, averageNormal);

			if (d == 0.0f)
			{
				continue;
			}

			++total;

			if (d < 0.0f)
			{
				++wrong;
			}
		}

		if (total > 0 && wrong * 2 > total)
		{
			flip = true;
			Core::Log::Warn("Engine", "Model", std::format("Mesh '{}': winding disagrees with normals on {}/{} triangles, flipping", mesh->mName.C_Str(), wrong, total));
		}
	}

	if (options.flipWinding)
	{
		flip = !flip;
	}

	if (flip)
	{
		for (size_t i = 0; i + 2 < indices.size(); i += 3)
		{
			std::swap(indices[i + 1], indices[i + 2]);
		}
	}

	auto gpu = std::make_unique<GPUMesh>();
	gpu->vao = std::make_unique<Core::VAO>();
	gpu->vbo = std::make_unique<Core::VBO>(reinterpret_cast<GLfloat*>(vertices.data()), static_cast<GLsizeiptr>(vertices.size() * sizeof(ModelVertex)));
	gpu->ebo = std::make_unique<Core::EBO>(indices.data(), static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)));

	gpu->vao->Bind();
	gpu->vbo->Bind();
	gpu->ebo->Bind();

	auto offset = [](size_t o)
		{
			return reinterpret_cast<const void*>(o);
		};
	constexpr GLsizeiptr stride = sizeof(ModelVertex);
	gpu->vao->LinkAttributes(*gpu->vbo, 0, 3, GL_FLOAT, stride, offset(offsetof(ModelVertex, position)));
	gpu->vao->LinkAttributes(*gpu->vbo, 1, 3, GL_FLOAT, stride, offset(offsetof(ModelVertex, normal)));
	gpu->vao->LinkAttributes(*gpu->vbo, 2, 2, GL_FLOAT, stride, offset(offsetof(ModelVertex, uv0)));
	gpu->vao->LinkAttributes(*gpu->vbo, 3, 4, GL_FLOAT, stride, offset(offsetof(ModelVertex, tangent)));
	gpu->vao->LinkAttributes(*gpu->vbo, 4, 4, GL_FLOAT, stride, offset(offsetof(ModelVertex, color)));
	gpu->vao->LinkAttributes(*gpu->vbo, 5, 2, GL_FLOAT, stride, offset(offsetof(ModelVertex, uv1)));

	gpu->vao->Unbind();
	gpu->vbo->Unbind();
	gpu->ebo->Unbind();

	gpu->indexCount = static_cast<GLsizei>(indices.size());
	gpu->hasVertexColors = hasColors;
	gpu->boundsMin = minB;
	gpu->boundsMax = maxB;
	gpu->material = std::min(mesh->mMaterialIndex, static_cast<unsigned>(materials.size() - 1));
	triangleCount += indices.size() / 3;

	EnsureMaterial(scene, gpu->material);

	if (!mesh->HasTextureCoords(0) && materials[gpu->material].diffuse)
	{
		currentMaterial = materials[gpu->material].name;
		ReportIssue("", std::format("mesh '{}' has a texture but no UV coordinates (no 'vt' data in the file), so it cannot be textured", mesh->mName.C_Str()));
	}

	return gpu;
}

std::shared_ptr<Engine::ModelTexture> Engine::Model::FindTexture(const aiScene* scene, const aiMaterial* material, std::initializer_list<int> types, bool srgb, unsigned* uvIndex)
{
	for (int t : types)
	{
		const aiTextureType type = static_cast<aiTextureType>(t);
		if (material->GetTextureCount(type) == 0)
		{
			continue;
		}

		aiString path;
		aiTextureMapMode mode[2] = { aiTextureMapMode_Wrap, aiTextureMapMode_Wrap };

		unsigned uv = 0;

		if (material->GetTexture(type, 0, &path, nullptr, &uv, nullptr, nullptr, mode) != AI_SUCCESS)
		{
			continue;
		}

		std::shared_ptr<ModelTexture> texture = LoadTexture(scene, path.C_Str(), srgb, ToGLWrap(mode[0], srgb), ToGLWrap(mode[1], srgb));
		if (!texture)
		{
			continue;
		}

		if (type == aiTextureType_HEIGHT && !(texture->channels >= 3 && texture->looksLikeNormalMap))
		{
			continue;
		}

		if (uvIndex)
		{
			*uvIndex = uv;
		}

		return texture;
	}

	return nullptr;
}

std::shared_ptr<Engine::ModelTexture> Engine::Model::LoadTexture(const aiScene* scene, const std::string& rawPath, bool srgb, GLint wrapS, GLint wrapT)
{
	if (rawPath.empty())
	{
		return nullptr;
	}

	const std::string key = std::format("{}|{}|{}|{}", rawPath, srgb, wrapS, wrapT);
	if (auto it = textureCache.find(key); it != textureCache.end())
	{
		return it->second;
	}

	stbi_set_flip_vertically_on_load(false);

	int width = 0, height = 0, channels = 0;
	std::unique_ptr<unsigned char, void(*)(void*)> decoded(nullptr, stbi_image_free);
	std::vector<unsigned char> rawTexels;
	const unsigned char* data = nullptr;
	std::string failReason;

	if (const aiTexture* embedded = scene->GetEmbeddedTexture(rawPath.c_str()))
	{
		if (embedded->mHeight == 0)
		{
			decoded.reset(stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(embedded->pcData), static_cast<int>(embedded->mWidth), &width, &height, &channels, 0));
			data = decoded.get();
		}
		else
		{
			width = static_cast<int>(embedded->mWidth);
			height = static_cast<int>(embedded->mHeight);
			channels = 4;
			rawTexels.resize(static_cast<size_t>(width) * height * 4);

			for (size_t i = 0; i < static_cast<size_t>(width) * height; ++i)
			{
				const aiTexel& t = embedded->pcData[i];
				rawTexels[i * 4 + 0] = t.r;
				rawTexels[i * 4 + 1] = t.g;
				rawTexels[i * 4 + 2] = t.b;
				rawTexels[i * 4 + 3] = t.a;
			}

			data = rawTexels.data();
		}
	}
	else
	{
		const std::filesystem::path resolved = ResolveTexturePath(rawPath);
		if (!resolved.empty())
		{
			decoded.reset(stbi_load(resolved.string().c_str(), &width, &height, &channels, 0));
			data = decoded.get();

			if (!data)
			{
				const std::string extension = Lower(resolved.extension().string());
				const char* stbReason = stbi_failure_reason();

				if (!IsImageExtension(extension))
				{
					failReason = std::format("found '{}' but the format '{}' is not supported, convert it to png/jpg/tga/bmp", resolved.string(), extension);
				}
				else
				{
					failReason = std::format("found '{}' but it could not be decoded ({})", resolved.string(), stbReason ? stbReason : "unknown error");
				}
			}
		}
		else
		{
			failReason = "file not found (searched next to the model, in texture folders and in subfolders)";
		}
	}

	if (!data || width <= 0 || height <= 0 || channels < 1 || channels > 4)
	{
		ReportIssue(rawPath, failReason.empty() ? std::string("embedded texture data could not be decoded") : failReason);
		textureCache[key] = nullptr;

		return nullptr;
	}

	auto texture = std::make_shared<ModelTexture>();
	texture->channels = channels;

	const size_t pixelCount = static_cast<size_t>(width) * height;

	if (channels == 4)
	{
		for (size_t i = 3; i < pixelCount * 4; i += 4)
		{
			if (data[i] < 255)
			{
				texture->hasTransparency = true;
				break;
			}
		}
	}

	if (channels >= 3)
	{
		const size_t step = std::max<size_t>(1, pixelCount / 4096);
		double r = 0.0, g = 0.0, b = 0.0;
		size_t samples = 0;

		for (size_t p = 0; p < pixelCount; p += step)
		{
			const unsigned char* pixel = data + p * channels;
			r += pixel[0];
			g += pixel[1];
			b += pixel[2];
			++samples;
		}

		const double scale = 255.0 * static_cast<double>(samples);
		r /= scale;
		g /= scale;
		b /= scale;

		texture->looksLikeNormalMap = b > 0.6 && std::abs(r - 0.5) < 0.2 && std::abs(g - 0.5) < 0.2;
	}

	GLenum format = GL_RGBA;
	GLint internalFormat = GL_RGBA8;
	GLint swizzle[4] = { GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA };

	switch (channels)
	{
	case 1:
		format = GL_RED;
		internalFormat = GL_R8;
		swizzle[0] = GL_RED;
		swizzle[1] = GL_RED;
		swizzle[2] = GL_RED;
		swizzle[3] = GL_ONE;
		break;

	case 2:
		format = GL_RG;
		internalFormat = GL_RG8;
		swizzle[0] = GL_RED;
		swizzle[1] = GL_RED;
		swizzle[2] = GL_RED;
		swizzle[3] = GL_GREEN;
		break;

	case 3:
		format = GL_RGB;
		internalFormat = srgb ? GL_SRGB8 : GL_RGB8;
		break;

	default:
		format = GL_RGBA;
		internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
		break;
	}

	glGenTextures(1, &texture->id);
	glBindTexture(GL_TEXTURE_2D, texture->id);

	GLint previousAlignment = 4;
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);

	glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);

	if (channels < 3)
	{
		glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
	}

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapS);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapT);
	glGenerateMipmap(GL_TEXTURE_2D);

	glBindTexture(GL_TEXTURE_2D, 0);

	textureCache[key] = texture;
	return texture;
}

std::filesystem::path Engine::Model::ResolveTexturePath(const std::string& rawPath)
{
	std::string normalized = rawPath;
	std::replace(normalized.begin(), normalized.end(), '\\', '/');
	if (StartsWith(normalized, "file://"))
	{
		normalized.erase(0, 7);
	}

	const std::filesystem::path given(normalized);
	const std::filesystem::path filename = given.filename();

	std::vector<std::filesystem::path> candidates;
	if (given.is_absolute())
	{
		candidates.emplace_back(given);
	}

	candidates.emplace_back(directory / given);
	candidates.emplace_back(directory / filename);

	for (const char* folder : { "textures", "Textures", "texture", "Texture", "maps", "Maps", "materials", "Materials" })
	{
		candidates.emplace_back(directory / folder / filename);
		candidates.emplace_back(directory.parent_path() / folder / filename);
	}

	for (const std::filesystem::path& candidate : candidates)
	{
		std::error_code errorCode;
		if (std::filesystem::is_regular_file(candidate, errorCode))
		{
			return candidate;
		}

		for (const char* ext : { ".png", ".jpg", ".jpeg", ".tga", ".bmp" })
		{
			std::filesystem::path alt = candidate;
			alt.replace_extension(ext);
			if (std::filesystem::is_regular_file(alt, errorCode))
			{
				return alt;
			}
		}
	}

	return filename.empty() ? std::filesystem::path() : FindInIndex(filename.string());
}

void Engine::Model::Render()
{
	if (!loaded)
	{
		return;
	}

	PrepareFrame();

	glFrontFace(GL_CCW);
	glCullFace(GL_BACK);
	glEnable(GL_CULL_FACE);

	if (!firstFrameRendered)
	{
		firstFrameRendered = true;

		if (!drawn)
		{
			DrawModel();
		}
	}
}

void Engine::Model::Update()
{
	if (!loaded)
	{
		return;
	}

	PrepareFrame();
	DrawModel();
}

void Engine::Model::PrepareFrame()
{
	shader.Activate();

	glUniform3fv(uniform.ambientColor, 1, glm::value_ptr(ambientColor));
	glUniform3fv(uniform.lightAttenuation, 1, glm::value_ptr(lightAttenuation));
	glUniform1i(uniform.applyGamma, applyGamma ? 1 : 0);
	glUniform1f(uniform.normalYSign, options.flipNormalGreen ? -1.0f : 1.0f);

	RefreshWorldCache();
}

void Engine::Model::RefreshWorldCache()
{
	const glm::mat4 base = transform.GetMatrix();
	if (cacheValid && base == cachedTransform)
	{
		return;
	}

	for (DrawItem& item : drawItems)
	{
		item.world = base * item.matrix;

		const glm::mat3 linear(item.world);
		const float det = glm::determinant(linear);

		item.mirrored = det < 0.0f;
		item.normalMatrix = std::abs(det) > 1e-12f ? glm::transpose(glm::inverse(linear)) : glm::mat3(1.0f);
		item.worldCenter = glm::vec3(base * glm::vec4(item.localCenter, 1.0f));
	}

	cachedTransform = base;
	cacheValid = true;
}

void Engine::Model::BindMaterial(const Material& material)
{
	glUniform4fv(uniform.baseColor, 1, glm::value_ptr(material.baseColor));
	glUniform3fv(uniform.specularColor, 1, glm::value_ptr(material.specularColor));
	glUniform3fv(uniform.emissiveColor, 1, glm::value_ptr(material.emissiveColor));
	glUniform1f(uniform.shininess, material.shininess);
	glUniform1f(uniform.metallic, material.metallic);
	glUniform1f(uniform.roughness, material.roughness);
	glUniform1f(uniform.alphaCutoff, material.alphaCutoff);
	glUniform1i(uniform.alphaMode, static_cast<int>(material.alphaMode));
	glUniform1i(uniform.usePBR, material.usePBR ? 1 : 0);
	glUniform1i(uniform.specularMode, material.specularMode);
	glUniform1i(uniform.occlusionUV1, material.occlusionUV1 ? 1 : 0);
	glUniform1i(uniform.opacityChannel, material.opacityChannel);

	glUniform1i(uniform.hasDiffuse, material.diffuse ? 1 : 0);
	glUniform1i(uniform.hasNormal, material.normal ? 1 : 0);
	glUniform1i(uniform.hasEmissive, material.emissive ? 1 : 0);
	glUniform1i(uniform.hasOcclusion, material.occlusion ? 1 : 0);
	glUniform1i(uniform.hasOpacity, material.opacity ? 1 : 0);

	auto bind = [](GLenum unit, const std::shared_ptr<ModelTexture>& t)
		{
			if (t)
			{
				glActiveTexture(unit);
				glBindTexture(GL_TEXTURE_2D, t->id);
			}
		};

	bind(GL_TEXTURE0, material.diffuse);
	bind(GL_TEXTURE1, material.specular);
	bind(GL_TEXTURE2, material.normal);
	bind(GL_TEXTURE3, material.emissive);
	bind(GL_TEXTURE4, material.occlusion);
	bind(GL_TEXTURE5, material.opacity);
}

void Engine::Model::SetCullState(int cullMode, bool clockwise)
{
	if (appliedFrontFace != static_cast<int>(clockwise))
	{
		glFrontFace(clockwise ? GL_CW : GL_CCW);
		appliedFrontFace = static_cast<int>(clockwise);
	}

	if (appliedCull == cullMode)
	{
		return;
	}
	appliedCull = cullMode;

	if (cullMode == 0)
	{
		glDisable(GL_CULL_FACE);
	}
	else
	{
		glEnable(GL_CULL_FACE);
		glCullFace(cullMode == 1 ? GL_BACK : GL_FRONT);
	}
}

void Engine::Model::DrawItemNow(const DrawItem& item, bool blendPass)
{
	const GPUMesh& mesh = *meshes[item.mesh];
	const Material& material = materials[mesh.material];

	if (mesh.material != lastMaterial)
	{
		BindMaterial(material);
		lastMaterial = mesh.material;
	}

	glUniformMatrix4fv(uniform.model, 1, GL_FALSE, glm::value_ptr(item.world));
	glUniformMatrix3fv(uniform.normalMatrix, 1, GL_FALSE, glm::value_ptr(item.normalMatrix));
	glUniform1f(uniform.tbnSign, item.mirrored ? -1.0f : 1.0f);
	glUniform1i(uniform.useVertexColor, options.useVertexColor && mesh.hasVertexColors ? 1 : 0);

	bool twoSided = material.doubleSided;
	if (options.cullMode == CullMode::ForceCull)
	{
		twoSided = false;
	}
	else if (options.cullMode == CullMode::ForceNoCull)
	{
		twoSided = true;
	}
	glUniform1i(uniform.doubleSided, twoSided ? 1 : 0);

	if (!twoSided)
	{
		SetCullState(1, item.mirrored);
		DrawMesh(mesh);
	}
	else if (blendPass)
	{
		SetCullState(2, item.mirrored);
		DrawMesh(mesh);
		SetCullState(1, item.mirrored);
		DrawMesh(mesh);
	}
	else
	{
		SetCullState(0, item.mirrored);
		DrawMesh(mesh);
	}
}

void Engine::Model::DrawMesh(const GPUMesh& mesh) const
{
	mesh.vao->Bind();
	glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, nullptr);
}

void Engine::Model::DrawModel()
{
	const GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);
	const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);

	lastMaterial = -1;
	appliedCull = -1;
	appliedFrontFace = -1;

	for (size_t index : opaqueOrder)
	{
		DrawItemNow(drawItems[index], false);
	}

	if (!blendOrder.empty())
	{
		glm::vec3 camera(0.0f);
		if (uniform.cameraPosition >= 0)
		{
			glGetUniformfv(shader.programID, uniform.cameraPosition, glm::value_ptr(camera));
		}

		std::sort(blendOrder.begin(), blendOrder.end(), [this, &camera](size_t a, size_t b)
			{
				const glm::vec3 da = drawItems[a].worldCenter - camera;
				const glm::vec3 db = drawItems[b].worldCenter - camera;

				return glm::dot(da, da) > glm::dot(db, db);
			}
		);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);

		for (size_t index : blendOrder)
		{
			DrawItemNow(drawItems[index], true);
		}

		glDepthMask(GL_TRUE);
	}

	glFrontFace(GL_CCW);
	glCullFace(GL_BACK);
	cullWasEnabled ? glEnable(GL_CULL_FACE) : glDisable(GL_CULL_FACE);
	blendWasEnabled ? glEnable(GL_BLEND) : glDisable(GL_BLEND);
	glBindVertexArray(0);
	glActiveTexture(GL_TEXTURE0);

	drawn = true;
}

bool Engine::Model::IsLoaded() const
{
	return loaded;
}

size_t Engine::Model::GetMeshCount() const
{
	return meshes.size();
}

size_t Engine::Model::GetInstanceCount() const
{
	return drawItems.size();
}

size_t Engine::Model::GetMaterialCount() const
{
	return materials.size();
}

size_t Engine::Model::GetTriangleCount() const
{
	return triangleCount;
}

void Engine::Model::ReportIssue(const std::string& path, const std::string& reason)
{
	const std::string key = currentMaterial + "|" + path + "|" + reason;
	if (!reportedIssues.insert(key).second)
	{
		return;
	}

	textureIssues.emplace_back(TextureIssue{ currentMaterial, path, reason });

	const std::string message = path.empty()
		? std::format("'{}' {}", name, reason)
		: std::format("'{}' material '{}': texture '{}' - {}", name, currentMaterial, path, reason);

	Core::Log::Warn("Engine", "Model", message);

	if (options.onWarning)
	{
		options.onWarning(message);
	}
}

void Engine::Model::CheckObjMaterialLibrary()
{
	currentMaterial = "(obj)";

	std::ifstream file(filePath);
	if (!file)
	{
		return;
	}

	std::vector<std::string> libraries;
	std::string line;
	for (int i = 0; i < 5000 && std::getline(file, line); ++i)
	{
		if (StartsWith(line, "mtllib"))
		{
			const std::string value = Trim(line.substr(6));
			if (!value.empty())
			{
				libraries.emplace_back(value);
			}
		}
	}

	if (libraries.empty())
	{
		ReportIssue("", "the OBJ has no 'mtllib' line, so it has no materials and therefore no textures");
		return;
	}

	for (const std::string& library : libraries)
	{
		std::string normalized = library;
		std::replace(normalized.begin(), normalized.end(), '\\', '/');

		std::error_code errorCode;
		bool found = std::filesystem::is_regular_file(directory / normalized, errorCode);

		if (!found && normalized.find(' ') != std::string::npos)
		{
			std::istringstream stream(normalized);
			std::string token;
			while (stream >> token)
			{
				found = found || std::filesystem::is_regular_file(directory / token, errorCode);
			}
		}

		if (!found)
		{
			ReportIssue(library, "material library (.mtl) not found next to the OBJ, so no textures can be loaded");
		}
	}
}

std::filesystem::path Engine::Model::FindInIndex(const std::string& filename)
{
	if (!fileIndexBuilt)
	{
		fileIndexBuilt = true;

		std::error_code errorCode;
		const std::filesystem::path root = directory.parent_path().empty() ? directory : directory.parent_path();

		size_t visited = 0;
		for (std::filesystem::recursive_directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, errorCode), end; !errorCode && it != end && visited < 20000; it.increment(errorCode))
		{
			++visited;

			if (!it->is_regular_file(errorCode))
			{
				continue;
			}

			const std::filesystem::path& path = it->path();
			fileIndex.emplace(Lower(path.filename().string()), path);

			if (IsImageExtension(Lower(path.extension().string())))
			{
				fileIndex.emplace("stem:" + Lower(path.stem().string()), path);
			}
		}
	}

	const std::filesystem::path query = filename;

	if (auto it = fileIndex.find(Lower(query.filename().string())); it != fileIndex.end())
	{
		return it->second;
	}
	if (auto it = fileIndex.find("stem:" + Lower(query.stem().string())); it != fileIndex.end())
	{
		return it->second;
	}

	return {};
}

const std::vector<Engine::TextureIssue>& Engine::Model::GetTextureIssues() const
{
	return textureIssues;
}

bool Engine::Model::HasTextureIssues() const
{
	return !textureIssues.empty();
}

std::string Engine::Model::GetMaterialReport() const
{
	std::string result;

	for (const Material& material : materials)
	{
		if (material.loaded)
		{
			result += std::format("{}: {}\n", material.name.empty() ? "(unnamed)" : material.name, material.report);
		}
	}

	return result;
}

std::filesystem::path Engine::Model::DiscoverTexture(const std::string& materialName, TextureSlot slot)
{
	if (!localImagesBuilt)
	{
		localImagesBuilt = true;

		std::error_code errorCode;
		const std::filesystem::path root = directory.empty() ? std::filesystem::path(".") : directory;

		size_t visited = 0;
		for (std::filesystem::recursive_directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, errorCode), end; !errorCode && it != end && visited < 5000; it.increment(errorCode))
		{
			++visited;

			if (!it->is_regular_file(errorCode))
			{
				continue;
			}

			const std::filesystem::path& path = it->path();
			if (IsImageExtension(Lower(path.extension().string())))
			{
				localImages.emplace(Lower(path.stem().string()), path);
			}
		}
	}

	if (localImages.empty())
	{
		return {};
	}

	static const std::vector<std::string> diffuseSuffixes = { "", "_diffuse", "_albedo", "_basecolor", "_base_color", "_color", "_colour", "_col", "_diff", "_d", "_tex", "_texture", "-diffuse", "-albedo", "-color" };
	static const std::vector<std::string> normalSuffixes = { "_normal", "_normals", "_nrm", "_norm", "_nor", "_n", "_normalgl", "_normal_gl", "_normaldx", "_bump", "-normal" };
	static const std::vector<std::string> specularSuffixes = { "_specular", "_spec", "_s", "_gloss", "_glossiness", "-specular" };
	static const std::vector<std::string> emissiveSuffixes = { "_emissive", "_emission", "_emit", "_glow", "_e" };
	static const std::vector<std::string> occlusionSuffixes = { "_ao", "_occlusion", "_ambientocclusion", "_ambient_occlusion" };

	const std::vector<std::string>* suffixes = &diffuseSuffixes;
	switch (slot)
	{
	case TextureSlot::Normal: suffixes = &normalSuffixes; break;
	case TextureSlot::Specular: suffixes = &specularSuffixes; break;
	case TextureSlot::Emissive: suffixes = &emissiveSuffixes; break;
	case TextureSlot::Occlusion: suffixes = &occlusionSuffixes; break;
	default: break;
	}

	auto looksLikeOtherSlot = [&](const std::string& stem)
		{
			for (const std::vector<std::string>* list : { &normalSuffixes, &specularSuffixes, &emissiveSuffixes, &occlusionSuffixes })
			{
				for (const std::string& suffix : *list)
				{
					if (EndsWith(stem, suffix))
					{
						return true;
					}
				}
			}

			return false;
		};

	std::vector<std::string> bases;
	auto addBase = [&](std::string base)
		{
			base = Lower(Trim(base));

			const size_t dot = base.rfind('.');
			if (dot != std::string::npos && dot + 1 < base.size() && std::all_of(base.begin() + dot + 1, base.end(), [](unsigned char c) { return std::isdigit(c) != 0; }))
			{
				base.erase(dot);
			}

			for (const std::string tail : { "_mat", "-mat", " mat", "_material", "-material", " material" })
			{
				if (EndsWith(base, tail))
				{
					base.erase(base.size() - tail.size());
				}
			}

			if (base.empty())
			{
				return;
			}

			std::string underscored = base;
			std::replace(underscored.begin(), underscored.end(), ' ', '_');

			for (const std::string& candidate : { base, underscored })
			{
				if (std::find(bases.begin(), bases.end(), candidate) == bases.end())
				{
					bases.emplace_back(candidate);
				}
			}
		};

	addBase(materialName);
	addBase(std::filesystem::path(filePath).stem().string());

	for (const std::string& base : bases)
	{
		for (const std::string& suffix : *suffixes)
		{
			if (auto it = localImages.find(base + suffix); it != localImages.end())
			{
				return it->second;
			}
		}
	}

	if (slot != TextureSlot::Diffuse)
	{
		return {};
	}

	for (const std::string& base : bases)
	{
		if (base.size() < 3)
		{
			continue;
		}

		std::string bestStem;
		std::filesystem::path best;
		for (const auto& [stem, path] : localImages)
		{
			if (StartsWith(stem, base) && !looksLikeOtherSlot(stem) && (bestStem.empty() || stem < bestStem))
			{
				bestStem = stem;
				best = path;
			}
		}

		if (!best.empty())
		{
			return best;
		}
	}

	std::filesystem::path only;
	int count = 0;
	for (const auto& [stem, path] : localImages)
	{
		if (!looksLikeOtherSlot(stem))
		{
			only = path;
			++count;
		}
	}

	return count == 1 ? only : std::filesystem::path();
}
