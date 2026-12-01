#pragma once

#ifndef ENGINE_WORLD_SCENE_H
#define ENGINE_WORLD_SCENE_H

#include "App/Graphics/Shader/FBO.h"
#include "App/App.h"

#include "Scene.h"
#include "../Sky/Sky.h"
#include "../Grid/Grid.h"
#include "../Object/Camera/Camera.h"

namespace Engine
{
	class World : public Scene
	{
	private:
		Core::FBO fbo;

		Sky sky;
		Grid grid;

	public:
		Camera camera;

	public:
		World(Core::App& app);
		virtual ~World() = default;

		void Render() override;
		void Update() override;

		Camera GetCamera() const override;
		GLuint GetViewportTexture() const override;
		glm::vec2 GetViewportSize() const override;
	};
}

#endif
