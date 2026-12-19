#pragma once

#ifndef ENGINE_MODEL_H
#define ENGINE_MODEL_H

#include <string>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <format>
#include <fstream>
#include <sstream>
#include <cstddef>
#include <limits>
#include <filesystem>
#include <functional>
#include <initializer_list>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <vector>
#include <system_error>

#include <glad/gl.h>
#include <stb_image.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#if __has_include(<assimp/GltfMaterial.h>)
#include <assimp/GltfMaterial.h>
#endif

#include "../Mesh/Mesh.h"

struct aiScene;
struct aiNode;
struct aiMesh;
struct aiMaterial;

namespace Engine
{
	enum struct UpAxis { Auto, X, Y, Z };
	enum struct CullMode { Auto, ForceCull, ForceNoCull };
	enum struct AlphaMode : int { Opaque = 0, Mask = 1, Blend = 2 };

	struct ModelImportOptions
	{
		float scale = 1.0f;

		UpAxis upAxis = UpAxis::Auto;

		bool flipUVs = true;
		bool autoFixWinding = true;
		bool flipWinding = false;
		bool flipNormalGreen = false;
		bool treatHeightAsNormal = true;
		bool useVertexColor = true;
		bool skipCollisionMeshes = true;
		int lodLevel = 0;

		CullMode cullMode = CullMode::Auto;

		float smoothingAngle = 80.0f;

		float fitSize = 0.0f;
		bool centerXZ = false;
		bool placeOnGround = false;

		bool autoDiscoverTextures = true;

		bool highlightMissingTextures = true;
		std::function<void(const std::string&)> onWarning;
	};

	struct TextureIssue
	{
		std::string material;
		std::string path;
		std::string reason;
	};

	struct ModelTexture
	{
		GLuint id = 0;
		int channels = 0;
		bool hasTransparency = false;
		bool looksLikeNormalMap = false;

		ModelTexture() = default;
		ModelTexture(const ModelTexture&) = delete;
		ModelTexture& operator=(const ModelTexture&) = delete;
		virtual ~ModelTexture();
	};

	class Model : public Mesh
	{
	public:
		bool applyGamma = true;
		glm::vec3 ambientColor = glm::vec3(0.2f);
		glm::vec3 lightAttenuation = glm::vec3(1.0f, 0.022f, 0.0019f);

	private:
		struct ModelVertex
		{
			glm::vec3 position;
			glm::vec3 normal;
			glm::vec2 uv0;
			glm::vec4 tangent;
			glm::vec4 color;
			glm::vec2 uv1;
		};

		struct Material
		{
			std::string name;
			bool loaded = false;

			glm::vec4 baseColor = glm::vec4(1.0f);
			glm::vec3 specularColor = glm::vec3(0.25f);
			glm::vec3 emissiveColor = glm::vec3(0.0f);
			float shininess = 32.0f;
			float metallic = 0.0f;
			float roughness = 1.0f;
			float alphaCutoff = 0.5f;
			AlphaMode alphaMode = AlphaMode::Opaque;
			bool doubleSided = false;
			bool usePBR = false;
			int specularMode = 0;
			bool occlusionUV1 = false;
			int opacityChannel = 0;
			std::string report;

			std::shared_ptr<ModelTexture> diffuse, specular, normal, emissive, occlusion, opacity;
		};

		struct GPUMesh
		{
			std::unique_ptr<Core::VAO> vao;
			std::unique_ptr<Core::VBO> vbo;
			std::unique_ptr<Core::EBO> ebo;
			GLsizei indexCount = 0;
			int material = 0;
			bool hasVertexColors = false;
			glm::vec3 boundsMin = glm::vec3(0.0f);
			glm::vec3 boundsMax = glm::vec3(0.0f);
		};

		struct DrawItem
		{
			int mesh = 0;
			glm::mat4 matrix = glm::mat4(1.0f);

			glm::vec3 localCenter = glm::vec3(0.0f);

			glm::mat4 world = glm::mat4(1.0f);
			glm::mat3 normalMatrix = glm::mat3(1.0f);
			glm::vec3 worldCenter = glm::vec3(0.0f);

			bool mirrored = false;
		};

		struct Uniforms
		{
			GLint model, cameraMatrix, normalMatrix, tbnSign;
			GLint cameraPosition, lightPosition, lightColor, ambientColor, lightAttenuation, applyGamma;
			GLint baseColor, specularColor, emissiveColor, shininess, metallic, roughness;
			GLint alphaCutoff, alphaMode, usePBR, specularMode, doubleSided, useVertexColor, normalYSign, occlusionUV1, opacityChannel;
			GLint hasDiffuse, hasNormal, hasEmissive, hasOcclusion, hasOpacity;
			GLint diffuseSampler, specularSampler, normalSampler, emissiveSampler, occlusionSampler, opacitySampler;
		};

		enum struct TextureSlot { Diffuse, Normal, Specular, Emissive, Occlusion };

		ModelImportOptions options;
		std::string filePath;
		std::filesystem::path directory;
		bool isGLTF = false;
		bool loaded = false;
		size_t triangleCount = 0;

		Uniforms uniform{};
		glm::mat4 importMatrix = glm::mat4(1.0f);

		std::vector<Material> materials;
		std::vector<std::unique_ptr<GPUMesh>> meshes;
		std::vector<DrawItem> drawItems;
		std::vector<size_t> opaqueOrder;
		std::vector<size_t> blendOrder;
		std::unordered_map<std::string, std::shared_ptr<ModelTexture>> textureCache;
		std::vector<int> aiToGpu;

		glm::mat4 cachedTransform = glm::mat4(0.0f);
		bool cacheValid = false;
		int lastMaterial = -1;
		int appliedCull = -1;
		int appliedFrontFace = -1;

		bool firstFrameRendered = false;
		bool drawn = false;

		std::vector<TextureIssue> textureIssues;
		std::unordered_set<std::string> reportedIssues;
		std::string currentMaterial;
		bool anyTextureRequested = false;
		std::unordered_map<std::string, std::filesystem::path> fileIndex;
		bool fileIndexBuilt = false;
		std::unordered_map<std::string, std::filesystem::path> localImages;
		bool localImagesBuilt = false;

	public:
		Model(const std::string& path, const ModelImportOptions& options = ModelImportOptions(), const std::string& vertexShader = ProjectDirectory "/Resource/Shader/Model/Model.vert", const std::string& fragmentShader = ProjectDirectory "/Resource/Shader/Model/Model.frag");
		Model(const Model&) = delete;
		Model& operator=(const Model&) = delete;
		virtual ~Model() override = default;

		void Render() override;
		void Update() override;

		bool IsLoaded() const;
		size_t GetMeshCount() const;
		size_t GetInstanceCount() const;
		size_t GetMaterialCount() const;
		size_t GetTriangleCount() const;

		const std::vector<TextureIssue>& GetTextureIssues() const;
		bool HasTextureIssues() const;
		std::string GetMaterialReport() const;

	private:
		void Initialize();
		void CacheUniforms();
		void Load();
		void ProcessNode(const aiScene* scene, const aiNode* node, const glm::mat4& parent);
		glm::mat4 ComputeImportMatrix(const aiScene* scene) const;
		bool IsSkippedNode(const std::string& rawName) const;

		void EnsureMaterial(const aiScene* scene, unsigned index);
		void LoadMaterial(const aiScene* scene, const aiMaterial* source, Material& material);
		std::unique_ptr<GPUMesh> BuildMesh(const aiScene* scene, const aiMesh* mesh);

		std::shared_ptr<ModelTexture> FindTexture(const aiScene* scene, const aiMaterial* material, std::initializer_list<int> types, bool srgb, unsigned* uvIndex = nullptr);
		std::shared_ptr<ModelTexture> LoadTexture(const aiScene* scene, const std::string& rawPath, bool srgb, GLint wrapS, GLint wrapT);
		std::filesystem::path ResolveTexturePath(const std::string& rawPath);
		std::filesystem::path FindInIndex(const std::string& filename);
		void ReportIssue(const std::string& path, const std::string& reason);
		void CheckObjMaterialLibrary();
		std::filesystem::path DiscoverTexture(const std::string& materialName, TextureSlot slot);

		void PrepareFrame();
		void DrawModel();
		void RefreshWorldCache();
		void BindMaterial(const Material& material);
		void DrawItemNow(const DrawItem& item, bool blendPass);
		void DrawMesh(const GPUMesh& mesh) const;
		void SetCullState(int cullMode, bool clockwise);
	};
}

#endif
