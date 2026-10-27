#include "Editor/Windows/ScreenWindow.h"

#include <sdl3/SDL.h>
#include <imgui.h>

namespace BigBoxEditor
{

	ScreenWindow::ScreenWindow(BigBox::Scene& scene)
		:EditorWindow("Screen"), m_scene(scene)
	{
	}

	void ScreenWindow::DrawContent()
	{
		m_hovered = ImGui::IsWindowHovered();

		ImVec2 availableSize = ImGui::GetContentRegionAvail();

		if (availableSize.x > 0.0f && availableSize.y > 0.0f)
		{
			m_scene.SetViewportSize(
				availableSize.x,
				availableSize.y
			);
		}

		int width = static_cast<int>(availableSize.x);
		int height = static_cast<int>(availableSize.y);

		if (width <= 0 || height <= 0) return;

		m_framebuffer.Resize(width, height);

		//Render our 3D scene into te framebuffer
		m_framebuffer.Bind();
		m_scene.Render(width, height);
		m_framebuffer.Unbind();

		//Show framebuffer texture inside ImGui window
		ImGui::Image(
			(ImTextureID)(intptr_t)m_framebuffer.GetColorTexture(),
			availableSize,
			ImVec2(0, 1),
			ImVec2(1, 0)
		);
	}

	void ScreenWindow::ProcessEvent(const SDL_Event& event)
	{
		// Handle mouse button down event to start camera control when clicking inside the window
		if(event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
		   event.button.button == SDL_BUTTON_RIGHT)
		{
			if (m_hovered)
			{
				m_cameraControll = true;
				m_firstMouse = true; // Reset first mouse to avoid jump
			}
		}

		if (event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
			event.button.button == SDL_BUTTON_RIGHT)
		{
			m_cameraControll = false;
		}


		if(m_cameraControll && event.type == SDL_EVENT_MOUSE_MOTION)
		{
			float mouseX = event.motion.x;
			float mouseY = event.motion.y;

			//Save the last mouse position to calculate the offset for camera rotation
			if (m_firstMouse)
			{
				m_lasMouseX = mouseX;
				m_lasMouseY = mouseY;
				m_firstMouse = false;
			}

			// Calculate the offset of the mouse movement
			float deltaX = mouseX - m_lasMouseX;
			float deltaY = m_lasMouseY - mouseY;

			m_lasMouseX = mouseX;
			m_lasMouseY = mouseY;

			// Rotate the camera based on the mouse movement
			m_scene.GetCamera().Rotate(deltaX, deltaY);
			SDL_Log("Mouse delta : % .2f, % .2f", deltaX, deltaY);
		}
	}

} // namespace BigBoxEditor
