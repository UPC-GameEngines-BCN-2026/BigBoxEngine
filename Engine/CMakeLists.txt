find_package(glm CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(DevIL REQUIRED)

# we do this to avoid having to manually add new source files to the CMakeLists.txt
file(GLOB_RECURSE ENGINE_CODE CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_library(Engine STATIC ${ENGINE_CODE} "Scene/GameObject.cpp" "Primitives/PrimitivesType.h" "Scene/Transform.h" "Scene/Transform.cpp" "Render/DebugDraw.h" "Render/DebugDraw.cpp" "Scene/CameraComponent.h" "Scene/CameraComponent.cpp" "Scene/Octree.h" "Core/Layer.h" "Scene/Component.h")

target_compile_definitions(Engine PRIVATE BIGBOX_PROJECT_ROOT="${CMAKE_SOURCE_DIR}")

# PUBLIC so Engine and Editor can both include engine headers as "Core/FrameTimer.h"
target_include_directories(Engine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" ${OPENGL_INCLUDE_DIR})

# nlohmann/json. PUBLIC because JsonUtils.h is also included from the Editor
target_compile_definitions(Engine PUBLIC JSON_NOEXCEPTION)

# PUBLIC because their headers appear in engine headers, so the Editor needs them too
target_link_libraries(Engine PUBLIC glm::glm)
target_link_libraries(Engine PUBLIC SDL3::SDL3)
target_link_libraries(Engine PUBLIC glad::glad)
target_link_libraries(Engine PUBLIC nlohmann_json::nlohmann_json)
target_link_libraries(Engine PUBLIC ${OPENGL_LIBRARIES})
# target_link_libraries(Engine PRIVATE assimp::assimp)

target_link_libraries(Engine PRIVATE assimp::assimp)
target_link_libraries(Engine PRIVATE DevIL::IL)
target_link_libraries(Engine PRIVATE DevIL::ILU)

# win32 to avoid building on other platforms. we use dxgi.lib for vram info
if(WIN32)
    target_link_libraries(Engine PRIVATE dxgi)
endif()
