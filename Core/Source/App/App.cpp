#include "App.h"

#ifdef _WIN32
std::string operatingSystem = "Windows";
#elif defined(__APPLE__) || defined(__MACH__)
std::string operatingSystem = "Macintosh";
#elif defined(__linux__)
std::string operatingSystem = "Linux";
#elif defined(__FREEBSD__)
std::string operatingSystem = "FreeBSD";
#elif defined(__unix__) || defined(__unix)
std::string operatingSystem = "Unix";
#else
std::string operatingSystem = "Unknown";
#endif

static Core::App* app = nullptr;

std::string Core::AppData::GetTitle() const
{
	std::string appTitle;
	if (!appName.empty() || !version.empty())
	{
		appTitle = appName;
	}

	return appTitle;
}

std::string Core::AppData::GetVersion() const
{
	auto appStage = [](DevelopmentStage developmentStage) -> std::string
		{
			switch (developmentStage)
			{
			case DevelopmentStage::Alpha: return "Alpha";
			case DevelopmentStage::Beta: return "Beta";
			case DevelopmentStage::ReleaseCandidate: return "Release candidate";
			case DevelopmentStage::Release: return "Release";
			default: return "Unknown";
			}
		};

	return std::format("v{}.{}.{}{} {} Build {}", version[0], version[1], version[2], subVersion, appStage(developmentStage), buildNumber);
}

Core::App::App(const AppData& data)
	: appData(data), running(true)
{
	app = this;

	// version system: major, minor, patch (Semantic versioning)
	if (!data.version.empty())
	{
		version = std::format("v{}.{}.{}{} {} Build {}", data.version[0], data.version[1], data.version[2], data.subVersion, GetDevelopmentStage(), data.buildNumber);
	}

	if (!data.appName.empty() || !data.version.empty())
	{
		appData.windowData.title = data.appName;
		title = data.appName;
	}

	window = std::make_unique<Window>(this->appData.windowData, appData.graphicsAPI);
	api = GetGraphicsAPI();

	Log::Initialize();
	if (!Log::Initialize())
	{
		std::println(stderr, "\033[31m[Error] Failed to initialize application logger. Logging is unavailable\033[0m\n");
	}

	Log::Info("Core", "Application", std::format("{} {}", title, version));
	Log::Info("Core", "Application", std::format("Operating system: {}", operatingSystem));
	Log::Info("Core", "Application", std::format("Graphics API: {} API", api));
	if (api == "Vulkan") 
	{
		Log::Warn("Core", "Graphics", "Vulkan graphics API is currently in an unstable state (Expect crashes). If possible, please avoid using it");
	}
	Log::Info("Core", "Application", std::format("Build: {}", GetConfigurations()));
	PrintGraphicsInformation();

	running = true;
}

Core::App::~App()
{
	running = false;
	app = nullptr;
}

void Core::App::Render()
{
	window->Render();
	graphics->Render();
}

void Core::App::Update()
{
	window->Input();
	window->Update();
	graphics->Update();
	graphics->ViewportResize();
}

void Core::App::PrintGraphicsInformation()
{
	Log::Info("Core", "Graphics", std::format(R"(Graphics device information:
	> Vendor:           {}
	> Renderer:         {}
	> Version:          {}
	> Shading language: {}
)", graphicsVendor, graphicsRenderer, graphicsVersion, graphicsShadingLanguage));
}

void Core::App::Quit()
{
	Log::Info("Core", "Application", "Shutdown application...");
	window->Close();
}

std::string Core::App::GetConfigurations() const
{
#ifdef NDEBUG
	return "Release";
#else
	return "Debug";
#endif
}

std::string Core::App::GetGraphicsAPI()
{
	switch (appData.graphicsAPI)
	{
	case GraphicsAPI::OpenGL:
		graphics = std::make_unique<OpenGL>(window->GetWindow());

		graphicsVendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
		graphicsRenderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
		graphicsVersion = reinterpret_cast<const char*>(glGetString(GL_VERSION));
		graphicsShadingLanguage = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));

		return "OpenGL";

		break;

	case GraphicsAPI::Vulkan:
		graphics = std::make_unique<Vulkan>(window->GetWindow(), appData.appName, appData.engineName);

		graphicsVendor = "NOT_AVAILABLE";
		graphicsRenderer = "NOT_AVAILABLE";
		graphicsVersion = "NOT_AVAILABLE";
		graphicsShadingLanguage = "NOT_AVAILABLE";

		return "Vulkan";

		break;

	default:
		graphics = std::make_unique<OpenGL>(window->GetWindow()); // Default to OpenGL graphics API

		graphicsVendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
		graphicsRenderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
		graphicsVersion = reinterpret_cast<const char*>(glGetString(GL_VERSION));
		graphicsShadingLanguage = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));

		return "OpenGL";

		break;
	}
}

std::string Core::App::GetTitle() const
{
	return title;
}

std::array<unsigned int, 3> Core::App::GetVersion() const
{
	return appData.version;
}

std::string Core::App::GetDevelopmentStage() const
{
	switch (appData.developmentStage)
	{
	case AppData::DevelopmentStage::Alpha: return "Alpha";
	case AppData::DevelopmentStage::Beta: return "Beta";
	case AppData::DevelopmentStage::ReleaseCandidate: return "Release candidate";
	case AppData::DevelopmentStage::Release: return "Release";
	default: return "Unknown";
	}
}

Core::App& Core::App::GetApplication()
{
	assert(app);
	return *app;
}
