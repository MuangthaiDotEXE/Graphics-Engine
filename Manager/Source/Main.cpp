#include <print>
#include <cstdio>

#include "Manager/Manager.h"

int main(int argc, char** argv)
{
	Core::AppData managerData;
	managerData.appName = "Project Manager";
	managerData.engineName = "No Engine";
	managerData.version = { 1, 0, 0 };
	managerData.subVersion = "";
	managerData.developmentStage = Core::AppData::DevelopmentStage::Alpha;
	managerData.buildNumber = 1;
	managerData.windowData.width = 854u;
	managerData.windowData.height = 480u;
	managerData.windowData.fullscreen = false;
	managerData.windowData.resizable = true;
	managerData.windowData.icon = ProjectDirectory "/Asset/Icon/Icon.png";
	managerData.graphicsAPI = Core::GraphicsAPI::OpenGL;

	try
	{
		for (size_t i = 0; i < argc; ++i)
		{
			if (std::string(argv[i]) == "--print")
			{
				std::println(stdout, "{}\n", std::string(argv[i + 1]));
			}

			if (std::string(argv[i]) == "--version")
			{
				std::println(stdout, "{} {}\n", managerData.GetTitle(), managerData.GetVersion());
			}
		}

		Manager::Manager manager(managerData);

		manager.Render();
		manager.Update();
	}
	catch (const std::exception& exception)
	{
		Core::Log::Critical("Manager", "Application", std::format("An exception was thrown: {}", exception.what()));

		return 1;
	}

	return 0;
}
