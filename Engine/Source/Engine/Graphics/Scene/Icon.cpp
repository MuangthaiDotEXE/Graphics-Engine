#include "Icon.h"

namespace
{
	static const std::array<std::string, 6> cubeTexture
	{
		ProjectDirectory "/Asset/Texture/Red_Brick_Texture.png",    // Front face
		ProjectDirectory "/Asset/Texture/Red_Brick_Texture.png",    // Right face
		ProjectDirectory "/Asset/Texture/Red_Brick_Texture.png",    // Back face
		ProjectDirectory "/Asset/Texture/Red_Brick_Texture.png",    // Left face
		ProjectDirectory "/Asset/Texture/Red_Brick_Texture.png",    // Bottom face
		ProjectDirectory "/Asset/Texture/Red_Brick_Texture.png"     // Top face
	};

	static const std::array<std::string, 6> cubeSpecular
	{
		ProjectDirectory "/Asset/Specular/Red_Brick_Texture_specular.png",    // Front face
		ProjectDirectory "/Asset/Specular/Red_Brick_Texture_specular.png",    // Right face
		ProjectDirectory "/Asset/Specular/Red_Brick_Texture_specular.png",    // Back face
		ProjectDirectory "/Asset/Specular/Red_Brick_Texture_specular.png",    // Left face
		ProjectDirectory "/Asset/Specular/Red_Brick_Texture_specular.png",    // Bottom face
		ProjectDirectory "/Asset/Specular/Red_Brick_Texture_specular.png"     // Top face
	};
}

Engine::Icon::Icon(Core::App& app)
	: Scene(app, "Icon"),
	camera(app.window->GetWindow(), Camera::ProjectionMode::Orthographic, Camera::RotationMode::Euler, glm::vec3(1.0f, 1.0f, 1.0f), 70.0f, 0.001f, 1000.0f),
	meshShader(ProjectDirectory "/Resource/Shader/Mesh/Mesh.vert", ProjectDirectory "/Resource/Shader/Mesh/Mesh.frag"),
	meshes(),
	fbo(app.window->GetFramebufferSize())
{
	auto cube = std::make_unique<Cube>(meshShader, std::vector<std::string>(cubeTexture.begin(), cubeTexture.end()), std::vector<std::string>(cubeSpecular.begin(), cubeSpecular.end()));
	cube->name = "Cube";
	cube->transform.position = glm::vec3(0.0f, 0.0f, 0.0f);
	meshes.emplace_back(std::move(cube));
}

void Engine::Icon::Render()
{
	glm::vec4 lightColor = glm::vec4(0.0f);
	glm::vec3 lightPosition = glm::vec3(0.0f);

	for (auto& mesh : meshes)
	{
		mesh->shader.Activate();

		glUniform4f(glGetUniformLocation(mesh->shader.programID, "lightColor"), lightColor.r, lightColor.g, lightColor.b, lightColor.w);
		glUniform3f(glGetUniformLocation(mesh->shader.programID, "lightPosition"), lightPosition.x, lightPosition.y, lightPosition.z);
		glUniform1f(glGetUniformLocation(mesh->shader.programID, "nearPlane"), camera.GetNearPlane());
		glUniform1f(glGetUniformLocation(mesh->shader.programID, "farPlane"), camera.GetFarPlane());

		mesh->Render();
	}
}

void Engine::Icon::Update()
{
	//glm::vec2 windowSize = app.window->GetFramebufferSize();
	//fbo.Resize(windowSize);

	//fbo.Bind();

	camera.Input();
	camera.UpdateMatrix(70.0f, 0.001f, 1000.0f, 2.5f);

	int windowWidth, windowHeight;
	glfwGetWindowSize(app.window->GetWindow(), &windowWidth, &windowHeight);
	selection.Update(app.window->GetWindow(), camera.GetView(), camera.GetProjection(), glm::vec2(0.0f), glm::vec2((float)windowWidth, (float)windowHeight), meshes, !ImGui::GetIO().WantCaptureMouse && !gizmo.IsInteracting());

	for (auto& mesh : meshes)
	{
		mesh->shader.Activate();
		glUniformMatrix4fv(glGetUniformLocation(mesh->shader.programID, "model"), 1, GL_FALSE, glm::value_ptr(mesh->transform.GetMatrix()));
		glUniform3f(glGetUniformLocation(mesh->shader.programID, "cameraPosition"), camera.GetPosition().x, camera.GetPosition().y, camera.GetPosition().z);
		camera.Matrix(mesh->shader, "cameraMatrix");

		mesh->Update();
	}

	selection.DrawOutline(camera);
	gizmo.Draw(selection.Get(), camera, glm::vec2(0.0f), glm::vec2((float)windowWidth, (float)windowHeight));

	//fbo.Unbind();
}

Engine::Camera Engine::Icon::GetCamera() const
{
	return camera;
}

GLuint Engine::Icon::GetViewportTexture() const
{
	return fbo.GetColorTexture();
}

glm::vec2 Engine::Icon::GetViewportSize() const
{
	return fbo.GetSize();
}
