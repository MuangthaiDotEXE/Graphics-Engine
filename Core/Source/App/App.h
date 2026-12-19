#pragma once

#ifndef APP_H
#define APP_H

#include <cstdio>
#include <array>
#include <memory>
#include <assert.h>
#include <chrono>
#include <string>
#include <print>
#include <format>
#include <optional>

#include <glad/gl.h>

#include "Window/Window.h"
#include "Graphics/Graphics.h"
#include "Graphics/OpenGL.h"
#include "Graphics/Vulkan.h"
#include "UserInterface/UserInterface.h"
#include "Log/Log.h"

namespace Core
{
	struct AppData
	{
		WindowData windowData = WindowData();
		GraphicsAPI graphicsAPI = GraphicsAPI::OpenGL;

		int buildNumber = 1;
		std::string appName = "App";
		std::string engineName = "Engine";
		std::string subVersion = "";
		std::array<unsigned int, 3> version = { 1, 0, 0 };

		enum struct DevelopmentStage
		{
			Alpha,
			Beta,
			ReleaseCandidate,
			Release
		};
		DevelopmentStage developmentStage = DevelopmentStage::Alpha;

		std::string GetTitle() const;
		std::string GetVersion() const;
	};
	
	class App
	{
	public:
		AppData appData;
		bool running;

		std::string title = "";
		std::string version = "";
		std::string api = "";

		std::string graphicsVendor = "";
		std::string graphicsRenderer = "";
		std::string graphicsVersion = "";
		std::string graphicsShadingLanguage = "";

		std::unique_ptr<Window> window;
		std::unique_ptr<Graphics> graphics;

	public:
		App(const AppData& data = AppData());
		virtual ~App();

		void Render();
		void Update();

		void PrintGraphicsInformation();
		void Quit();

		std::string GetConfigurations() const;
		std::string GetGraphicsAPI();
		std::string GetTitle() const;
		std::array<unsigned int, 3> GetVersion() const;
		std::string GetDevelopmentStage() const;
		static App& GetApplication();
	};
}

#endif
