#pragma once

#ifndef ENGINE_LIGHT_H
#define ENGINE_LIGHT_H

#include <vector>

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "App/Graphics/Shader/Shader.h"
#include "App/Graphics/Shader/VAO.h"
#include "App/Graphics/Shader/VBO.h"
#include "App/Graphics/Shader/EBO.h"

namespace Engine
{
	class Light
	{
	public:
		Core::Shader shader;
		Core::VAO vao;
		Core::VBO vbo;
		Core::EBO ebo;

		std::string name = "Light";
		std::string type;
		glm::vec4 color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

		bool visible;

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
		Light(bool visible = true);
		Light(const Core::Shader& shader, bool visible = true);
		virtual ~Light();

		void Render();
		void Update();

	private:
		void Initialize();
	};
}

#endif
