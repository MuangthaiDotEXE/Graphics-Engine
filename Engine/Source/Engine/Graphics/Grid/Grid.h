#pragma once

#ifndef ENGINE_GRID_H
#define ENGINE_GRID_H

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "App/Graphics/Shader/Shader.h"
#include "App/Graphics/Shader/VAO.h"
#include "App/Graphics/Shader/VBO.h"

namespace Engine
{
	class Grid
	{
	public:
		Core::Shader shader;
		Core::VAO vao;
		Core::VBO vbo;

		glm::mat4 view = glm::mat4(1.0f);
		glm::mat4 projection = glm::mat4(1.0f);

		float nearPlane, farPlane;

	public:
		Grid(float nearPlane = 0.001f, float farPlane = 1000.0f);
		Grid(const Core::Shader& shader, float nearPlane = 0.001f, float farPlane = 1000.0f);
		virtual ~Grid() = default;

		void Render();
		void Update();

		void SetView(glm::mat4 view);
		void SetProjection(glm::mat4 projection);
		void SetNearPlane(float nearPlane);
		void SetFarPlane(float farPlane);
	
	private:
		void Initialize();
	};
}

#endif
