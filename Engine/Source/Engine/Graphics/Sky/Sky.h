#pragma once

#ifndef ENGINE_SKY_H
#define ENGINE_SKY_H

#include <string>
#include <format>
#include <vector>
#include <optional>
#include <stdexcept>

#include <glad/gl.h>
#include <stb_image.h>

#include "App/Graphics/Shader/Shader.h"
#include "App/Graphics/Shader/VAO.h"
#include "App/Graphics/Shader/VBO.h"
#include "App/Graphics/Shader/EBO.h"
#include "App/Graphics/Texture/Cubemap.h"

namespace Engine
{
	class Sky    // Direction: right, left, top, bottom, front, back
	{
	public:
		Core::Shader shader;
		Core::VAO vao;
		Core::VBO vbo;
		Core::EBO ebo;
		Core::Cubemap cubemap;

	public:
		Sky(std::optional<std::vector<std::string>> cubemaps = std::nullopt);
		Sky(const Core::Shader& shader, 
			std::optional<std::vector<std::string>> cubemaps = std::nullopt
		);
		virtual ~Sky() = default;

		void Render();
		void Update();

	private:
		void Initialize();
	};
}

#endif
