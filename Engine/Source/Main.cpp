#include <cstdio>
#include <print>
#include <chrono>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

#include "Engine/Engine.h"
#include "Engine/Clock/Clock.h"

int main(int argc, char** argv)
{
#ifdef _WIN32
	HANDLE handleOut = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD dwordMode = 0;

	GetConsoleMode(handleOut, &dwordMode);
	dwordMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;

	SetConsoleMode(handleOut, dwordMode);
#endif

	Engine::Clock initializeTime, appTime;

	Core::AppData engineData{};
	engineData.appName = "Graphics Engine";
	engineData.engineName = "Graphics Engine";
	engineData.version = { 1, 0, 0 };
	engineData.subVersion = "";
	engineData.developmentStage = Core::AppData::DevelopmentStage::Alpha;
	engineData.buildNumber = 1;
	engineData.windowData.width = 854u;
	engineData.windowData.height = 480u;
	engineData.windowData.fullscreen = false;
	engineData.windowData.icon = ProjectDirectory "/Asset/Icon/Icon.png";
	engineData.graphicsAPI = Core::GraphicsAPI::OpenGL;

	try
	{
		for (size_t i = 0; i < argc; ++i)
		{
			if (std::string(argv[i]) == "-opengl")
			{
				engineData.graphicsAPI = Core::GraphicsAPI::OpenGL;
			}
			else if (std::string(argv[i]) == "-vulkan")
			{
				engineData.graphicsAPI = Core::GraphicsAPI::Vulkan;
			}

			if (std::string(argv[i]) == "--reset-window" && std::filesystem::exists("Window.state"))
			{
				std::filesystem::remove("Window.state");
			}

			if (std::string(argv[i]) == "--console")
			{
				// Add console window controlling
			}

			if (std::string(argv[i]) == "--print")
			{
				std::println(stdout, "{}\n", std::string(argv[i + 1]));
			}

			if (std::string(argv[i]) == "--version")
			{
				std::println(stdout, "{} {}\n", engineData.GetTitle(), engineData.GetVersion());
			}
		}

		Engine::Engine engine(engineData, Engine::SceneType::Sample);

		initializeTime.Stop();
#ifndef NDEBUG
		Core::Log::Debug("Engine", "Application", std::format("Application finished initialization in {} ({})", initializeTime.GetDurationInMilliseconds(), std::chrono::duration<double>(initializeTime.GetDurationInMilliseconds())));
#endif

		engine.Render();
		engine.Update();
	}
	catch (const std::exception& exception)
	{
		Core::Log::Critical("Engine", "Application", std::format("An exception was thrown: {}", exception.what()));

		return 1;
	}

	appTime.Stop();
#ifndef NDEBUG
	Core::Log::Debug("Engine", "Application", std::format("Application finished running in {} ({})", appTime.GetDurationInMilliseconds(), std::chrono::duration<double>(appTime.GetDurationInMilliseconds())));
#endif

	return 0;
}
