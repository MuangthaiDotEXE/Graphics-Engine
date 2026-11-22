#pragma once

#ifndef CORE_SHADER_H
#define CORE_SHADER_H

#include <sstream>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <type_traits>
#include <concepts>
#include <string>
#include <print>
#include <format>
#include <stdexcept>

#include <glad/gl.h>

#include "App/Utility/Utility.h"
#include "App/Log/Log.h"

namespace Core
{
	class Shader
	{
	public:
		GLuint programID;

		Shader(const std::string& vertexPath = ProjectDirectory "/Resource/Shader/Default.vert", const std::string& fragmentPath = ProjectDirectory "/Resource/Shader/Default.frag");
		virtual ~Shader();

		void Activate();
		void Delete();

	private:
		void Error(GLuint shader, const std::string& type);
	};
}

#endif
