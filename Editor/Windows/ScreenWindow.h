#pragma once

#include <string>
#include <utility>
#include <cstdint>

#include <imgui.h>

#include "Editor/EditorWindow.h"
#include "Render/Framebuffer.h"
#include "Editor/Selection.h"
#include "Scene/Scene.h"


namespace BigBoxEditor
{
	enum class ScreenTool { Navigate, Translate, Rotate, Scale };
	// Shows the engine Scene inside an ImGui window. The Scene belongs to the engine, this window only renders it into its own framebuffer.
	class ScreenWindow : public EditorWindow
	{
	public:
		explicit ScreenWindow(BigBox::Scene& scene, Selection& selection);

	protected:
		void DrawContent() override;
		void ProcessEvent(const SDL_Event& event) override;

	private:

		void HandleToolShortcuts();
		void DrawToolbar();
		void SetTool(ScreenTool tool);
		void DrawGizmo(const ImVec2& imagePos, const ImVec2& imageSize);
		void HandleMouseInput(const ImVec2& imagePos, const ImVec2& imageSize, bool imageHovered, bool gizmoVisible);

		ScreenTool m_tool = ScreenTool::Navigate;
		bool m_wasUsingGizmo = false; // To avoid switching to Navigate tool when releasing the mouse after using a gizmo

		BigBox::Scene& m_scene;
		Selection& m_selection;
		BigBox::Framebuffer m_framebuffer;

		bool m_cameraControll = false;
		bool m_hovered = false;
		bool m_firstMouse = true; // To avoid a jump in the camera when first clicking on the screen
		// Last mouse position, used to calculate the offset for camera rotation
		float m_lasMouseX = 0.0f;
		float m_lasMouseY = 0.0f;
		uint64_t m_lastFrameTicks = 0; // To calculate delta time for camera movement

		// Orbit camera control variables
		bool m_orbiting = false;
	};

} // namespace BigBoxEditor
