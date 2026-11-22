#pragma once

#ifndef ENGINE_MESH_H
#define ENGINE_MESH_H

#include <string>
#include <optional>
#include <vector>

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "App/Graphics/Shader/Shader.h"
#include "App/Graphics/Shader/VAO.h"
#include "App/Graphics/Shader/VBO.h"
#include "App/Graphics/Shader/EBO.h"
#include "App/Graphics/Texture/Texture.h"

namespace Engine
{
	class Mesh
	{
	public:
		Core::Shader shader;
		Core::VAO vao;
		Core::VBO vbo;
		Core::EBO ebo;
		Core::Texture diffuse;
		Core::Texture specular;

		std::string name = "Mesh";

		glm::vec3 boundsMin = glm::vec3(0.0f); // Local-space AABB
		glm::vec3 boundsMax = glm::vec3(0.0f);

	protected:
		bool diffusePath, specularPath;

	public:
		struct Transform
		{
			glm::vec3 position = glm::vec3(0.0f);
			glm::vec3 rotation = glm::vec3(0.0f);
			glm::vec3 scale = glm::vec3(1.0f);

			glm::mat4 GetMatrix() const;
		};

		Transform transform;

	public:		
		Mesh(const std::string& vertexShader, 
			const std::string& fragmentShader,
			std::vector<Vertex>& vertices, 
			std::vector<GLuint>& indices, 
			std::optional<std::vector<std::string>> diffuse, 
			std::optional<std::vector<std::string>> specular
		);
		Mesh(const Core::Shader& shader, 
			std::vector<Vertex>& vertices, 
			std::vector<GLuint>& indices, 
			std::optional<std::vector<std::string>> diffuse, 
			std::optional<std::vector<std::string>> specular
		);
		virtual ~Mesh() = default;

		virtual void Render() = 0;
		virtual void Update() = 0;

	protected:
		void ComputeBounds(const std::vector<Vertex>& vertices);
	};
}

#endif
