#pragma once

#ifndef ENGINE_MODEL_H
#define ENGINE_MODEL_H

#include <cctype>
#include <cmath>
#include <cstddef>
#include <format>
#include <limits>
#include <filesystem>
#include <initializer_list>
#include <memory>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <vector>

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stb_image.h>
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
	enum struct CullMode { Auto, ForceCull, ForceNoCull};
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
	};

	struct ModelTexture
	{
		GLuint id = 0;
		int channels = 0;
		bool hasTransparency = false;

		ModelTexture() = default;
		ModelTexture(const ModelTexture&) = delete;
		ModelTexture& operator=(const ModelTexture&) = delete;
		virtual ~ModelTexture();
	};

	class Model : public Mesh
	{
	public:
		bool applyGamma = true;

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

			std::shared_ptr<ModelTexture> diffuse, specular, normal, emissive, occlusion;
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
			GLint model, view, projection, normalMatrix, tbnSign;
			GLint viewPosition, lightDirection, lightColor, ambientColor, applyGamma;
			GLint baseColor, specularColor, emissiveColor, shininess, metallic, roughness;
			GLint alphaCutoff, alphaMode, usePBR, specularMode, doubleSided, useVertexColor, normalYSign, occlusionUV1;
			GLint hasDiffuse, hasNormal, hasEmissive, hasOcclusion;
			GLint diffuseSampler, specularSampler, normalSampler, emissiveSampler, occlusionSampler;
		};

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

		glm::mat4 viewMatrix = glm::mat4(1.0f);
		glm::mat4 projectionMatrix = glm::mat4(1.0f);
		glm::vec3 cameraPosition = glm::vec3(0.0f);
		glm::vec3 lightDirection = glm::normalize(glm::vec3(0.4f, 1.0f, 0.6f));
		glm::vec3 lightColor = glm::vec3(1.0f);
		glm::vec3 ambientColor = glm::vec3(0.15f);

		glm::mat4 cachedTransform = glm::mat4(0.0f);
		bool cacheValid = false;
		int lastMaterial = -1;
		
	public:
		Model(const std::string& path, const ModelImportOptions& options = ModelImportOptions(), const std::string& vertexShader = ProjectDirectory "/Resource/Shader/Model/Model.vert", const std::string& fragmentShader = ProjectDirectory "/Resource/Shader/Model/Model.frag");
		Model(const Model&) = delete;
		Model& operator=(const Model&) = delete;
		virtual ~Model() override = default;

		void Render() override;
		void Update() override;

		void SetCamera(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& cameraPosition);
		void SetDirectionalLight(const glm::vec3& directionToLight, const glm::vec3& color, const glm::vec3& ambient);

		bool IsLoaded() const;
		size_t GetMeshCount() const;
		size_t GetInstanceCount() const;
		size_t GetMaterialCount() const;
		size_t GetTriangleCount() const;

	private:
		void CacheUniforms();
		void Load();
		void ProcessNode(const aiScene* scene, const aiNode* node, const glm::mat4& parent);
		glm::mat4 ComputeImportMatrix(const aiScene* scene) const;
		bool IsSkippedNode(const std::string& rawName) const;

		void EnsureMaterial(const aiScene* scene, unsigned index);
		void LoadMaterial(const aiScene* scene, const aiMaterial* source, Material& material);
		std::unique_ptr<GPUMesh> BuildMesh(const aiScene* scene, const aiMesh* mesh);

		std::shared_ptr<ModelTexture> FindTexture(const aiScene* scene, const aiMaterial* material, std::initializer_list<int> types, bool srgb, unsigned* uvIndex = nullptr);
		std::shared_ptr<ModelTexture> LoadTexture(const aiScene* scene, const std::string& rawPath, bool srgb, GLint wrapS, GLint wrapT, bool useBorderColor = false);
		std::filesystem::path ResolveTexturePath(const std::string& rawPath) const;

		void RefreshWorldCache();
		void BindMaterial(const Material& material);
		void DrawItemNow(const DrawItem& item, bool blendPass);
		void DrawMesh(const GPUMesh& mesh) const;
	};
}

#endif
