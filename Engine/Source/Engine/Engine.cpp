#include "Engine.h"

Engine::Engine::Engine(const Core::AppData& appData, SceneType initialSceneType, UI ui)
	: app(appData), uiLayer(app.window.get())
{
	Core::Log::Info("Engine", "Engine", "Initialize engine...");

	InitializeScene(initialSceneType);
	
	if (ui == UI::Enable)
	{
		CreateUIs();
	}
}

Engine::Engine::~Engine()
{
	Core::Log::Info("Engine", "Engine", "Terminate engine...");
	Core::Log::Info("Engine", "Engine", "Done");
	Core::Log::Shutdown();
}

void Engine::Engine::Render()
{
	app.Render();

	for (auto& ui : uis)
	{
		ui->Render();
	}
		
	scene->Render();
}

void Engine::Engine::Update()
{
	while (!app.window->ShouldClose())
	{
		Time::Update();

		uiLayer.Start();
		scene->Update();

		if (defaultUI)
		{
			defaultUI->SetCameraPosition(scene->GetCamera().GetPosition());
		}

		for (auto& ui : uis)
		{
			ui->Update();
		}

		uiLayer.End();
		app.Update();
	}
}

void Engine::Engine::SwitchScene(SceneType sceneType)
{
	if (sceneType == activeSceneType)
	{
		return;
	}

	InitializeScene(sceneType);
}

void Engine::Engine::CreateUIs()
{
	Core::Log::Info("Engine", "User interface", "Create user interface...");

	auto uiDefault = std::make_unique<UserInterface::Default>(
		app.window.get(),
		app.appData.GetTitle(),
		app.appData.GetVersion(),
		app.GetGraphicsAPI(),
		scene->skyColor
	);
	defaultUI = uiDefault.get();
	uis.emplace_back(std::move(uiDefault));

	uis.emplace_back(std::make_unique<UserInterface::Hierarchy>(app.window.get()));
}

std::unique_ptr<Engine::Scene> Engine::Engine::CreateScene(SceneType sceneType)
{
	switch (sceneType)
	{
	case SceneType::Sample: return std::make_unique<Sample>(app);
	case SceneType::World: return std::make_unique<World>(app);
	case SceneType::Space: return std::make_unique<Space>(app);
	case SceneType::Icon: return std::make_unique<Icon>(app);
	}

	return nullptr;
}

void Engine::Engine::InitializeScene(SceneType sceneType)
{
	Core::Log::Info("Engine", "Scene", "Loading scene...");

	activeSceneType = sceneType;
	scene = CreateScene(sceneType);

	Core::Log::Info("Engine", "Scene", std::format("Loaded scene: {}", scene.get()->name));

	sample = dynamic_cast<Sample*>(scene.get());
	world = dynamic_cast<World*>(scene.get());
	space = dynamic_cast<Space*>(scene.get());
	icon = dynamic_cast<Icon*>(scene.get());
}
