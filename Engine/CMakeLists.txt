set(SOURCES
	"Source/Main.cpp"
	"Source/Engine/Engine.h"
	"Source/Engine/Engine.cpp"
	"Source/Engine/Clock/Clock.h"
	"Source/Engine/Clock/Clock.cpp"
	"Source/Engine/Time/Time.h"
	"Source/Engine/Time/Time.cpp"
	"Source/Engine/Graphics/Sky/Sky.h"
	"Source/Engine/Graphics/Sky/Sky.cpp"
	"Source/Engine/Graphics/Grid/Grid.h"
	"Source/Engine/Graphics/Grid/Grid.cpp"
	"Source/Engine/Graphics/Scene/Scene.h"
	"Source/Engine/Graphics/Scene/Scene.cpp"
	"Source/Engine/Graphics/Scene/Sample.h"
	"Source/Engine/Graphics/Scene/Sample.cpp"
	"Source/Engine/Graphics/Scene/World.h"
	"Source/Engine/Graphics/Scene/World.cpp"
	"Source/Engine/Graphics/Scene/Space.h"
	"Source/Engine/Graphics/Scene/Space.cpp"
	"Source/Engine/Graphics/Scene/Icon.h"
	"Source/Engine/Graphics/Scene/Icon.cpp"
	"Source/Engine/Graphics/Object/Object.h"
	"Source/Engine/Graphics/Object/Object.cpp"
	"Source/Engine/Graphics/Object/Mesh/Mesh.h"
	"Source/Engine/Graphics/Object/Mesh/Mesh.cpp"
	"Source/Engine/Graphics/Object/Mesh/Cube.h"
	"Source/Engine/Graphics/Object/Mesh/Cube.cpp"
	"Source/Engine/Graphics/Object/Mesh/Sphere.h"
	"Source/Engine/Graphics/Object/Mesh/Sphere.cpp"
	"Source/Engine/Graphics/Object/Mesh/Pyramid.h"
	"Source/Engine/Graphics/Object/Mesh/Pyramid.cpp"
	"Source/Engine/Graphics/Object/Mesh/Plane.h"
	"Source/Engine/Graphics/Object/Mesh/Plane.cpp"
	"Source/Engine/Graphics/Object/Mesh/Quad.h"
	"Source/Engine/Graphics/Object/Mesh/Quad.cpp"
	"Source/Engine/Graphics/Object/Mesh/Triangle.h"
	"Source/Engine/Graphics/Object/Mesh/Triangle.cpp"
	"Source/Engine/Graphics/Object/Model/Model.h"
	"Source/Engine/Graphics/Object/Model/Model.cpp"
	"Source/Engine/Graphics/Object/Camera/Camera.h"
	"Source/Engine/Graphics/Object/Camera/Camera.cpp"
	"Source/Engine/Graphics/Object/Light/Light.h"
	"Source/Engine/Graphics/Object/Light/Light.cpp"
	"Source/Engine/Graphics/Object/Selection/Selection.h"
	"Source/Engine/Graphics/Object/Selection/Selection.cpp"
	"Source/Engine/Graphics/Object/Gizmo/Gizmo.h"
	"Source/Engine/Graphics/Object/Gizmo/Gizmo.cpp"
	"Source/Engine/UserInterface/Default.h"
	"Source/Engine/UserInterface/Default.cpp"
	"Source/Engine/UserInterface/Hierarchy.h"
	"Source/Engine/UserInterface/Hierarchy.cpp"
)

add_executable(Engine)
target_sources(Engine PRIVATE ${SOURCES})

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SOURCES})

target_compile_definitions(Engine 
	PRIVATE
	ProjectDirectory=\"${PROJECT_SOURCE_DIR}\"
	EngineDirectory=\"${PROJECT_SOURCE_DIR}/Engine\"
	
	PRIVATE
	GLFW_INCLUDE_NONE
	GLM_ENABLE_EXPERIMENTAL
)

target_link_libraries(Engine Core)
target_include_directories(Engine PRIVATE "Source")

if (MSVC)
	set_target_properties(Engine 
						  PROPERTIES 
						  VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/Engine"
	)
endif()

if (WIN32)
	set_target_properties(Engine
						  PROPERTIES
						  WIN32_EXECUTABLE $<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>
	)

	if (MSVC)
		target_link_options(Engine 
							PRIVATE
							$<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:/ENTRY:mainCRTStartup>
		)
	endif()
endif()
