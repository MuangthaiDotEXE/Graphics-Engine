set(SOURCES
	 "Source/App/App.h" 
	 "Source/App/App.cpp" 
	 "Source/App/Window/Window.h" 
	 "Source/App/Window/Window.cpp"
	 "Source/App/Graphics/Graphics.h" 
	 "Source/App/Graphics/Graphics.cpp"
	 "Source/App/Graphics/OpenGL.h" 
	 "Source/App/Graphics/OpenGL.cpp"
	 "Source/App/Graphics/Vulkan.h" 
	 "Source/App/Graphics/Vulkan.cpp"
	 "Source/App/Graphics/Shader/Shader.h"
	 "Source/App/Graphics/Shader/Shader.cpp"
	 "Source/App/Graphics/Shader/VAO.h"
	 "Source/App/Graphics/Shader/VAO.cpp"
	 "Source/App/Graphics/Shader/VBO.h"
	 "Source/App/Graphics/Shader/VBO.cpp"
	 "Source/App/Graphics/Shader/EBO.h"
	 "Source/App/Graphics/Shader/EBO.cpp"
	 "Source/App/Graphics/Shader/FBO.h"
	 "Source/App/Graphics/Shader/FBO.cpp"
	 "Source/App/Graphics/Texture/Texture.h"
	 "Source/App/Graphics/Texture/Texture.cpp"
	 "Source/App/Graphics/Texture/Cubemap.h"
	 "Source/App/Graphics/Texture/Cubemap.cpp"
	 "Source/App/Graphics/Texture/stb.cpp"
	 "Source/App/UserInterface/UserInterface.h"
	 "Source/App/UserInterface/UserInterface.cpp"
	 "Source/App/UserInterface/Layer.h"
	 "Source/App/UserInterface/Layer.cpp"
	 "Source/App/Log/Log.h"
	 "Source/App/Log/Log.cpp"
	 "Source/App/Utility/Utility.h"
	 "Source/App/Utility/Utility.cpp"
)

add_library(Core STATIC)
target_sources(Core PRIVATE ${SOURCES})

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SOURCES})

target_compile_definitions(Core 
	PRIVATE
	ProjectDirectory=\"${PROJECT_SOURCE_DIR}\"
	CoreDirectory=\"${PROJECT_SOURCE_DIR}/Core\"
	
	PUBLIC
	GLFW_INCLUDE_NONE
	GLM_ENABLE_EXPERIMENTAL
)

add_library(glad "${CMAKE_SOURCE_DIR}/Library/glad/src/gl.c")

target_link_libraries(Core glfw OpenGL::GL Vulkan::Vulkan glad glm imgui imguizmo assimp::assimp)
target_include_directories(Core PUBLIC "Source") 
