#pragma once

#ifndef ENGINE_H
#define ENGINE_H

#include <print>
#include <optional>
#include <vector>

#include <glad/gl.h>

#include "App/UserInterface/UserInterface.h"
#include "App/UserInterface/Layer.h"
#include "App/Log/Log.h"
#include "App/App.h"

#include "Graphics/Scene/Scene.h"
#include "Graphics/Scene/Sample.h"
#include "Graphics/Scene/World.h"
#include "Graphics/Scene/Space.h"
#include "Graphics/Scene/Icon.h"
#include "UserInterface/Default.h"
#include "UserInterface/Hierarchy.h"
#include "Time/Time.h"

namespace Engine
{
	enum class SceneType
	{
		Sample,
		World,
		Space,
		Icon
	};

	enum class UI
	{
		Enable,
		Disable
	};

	class Engine
	{
	private:
		Core::App app;
		Core::UserInterface::Layer uiLayer;

		std::unique_ptr<Scene> scene;
		std::vector<std::unique_ptr<Core::UserInterface::UserInterface>> uis;
		UserInterface::Default* defaultUI = nullptr;

		Sample* sample;
		World* world;
		Space* space;
		Icon* icon;

		SceneType activeSceneType;

	public:
		Engine(const Core::AppData& appData, SceneType initialSceneType = SceneType::Sample, UI ui = UI::Enable);
		virtual ~Engine();

		void Render();
		void Update();

		void SwitchScene(SceneType sceneType);
		void CreateUIs();

	private:
		std::unique_ptr<Scene> CreateScene(SceneType sceneType);
		void InitializeScene(SceneType sceneType);
	};
}

#endif
