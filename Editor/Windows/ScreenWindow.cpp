#include "Editor/Windows/ScreenWindow.h"
#include "Scene/GameObject.h"

#include<glm/glm.hpp>
#include <sdl3/SDL.h>
#include <imgui.h>

namespace BigBoxEditor
{

	ScreenWindow::ScreenWindow(BigBox::Scene& scene, Selection& selection)
		:EditorWindow("Screen"),
		m_scene(scene),
		m_selection(selection)
	{
	}

	void ScreenWindow::DrawContent()
	{
		m_hovered = ImGui::IsWindowHovered();

		// Continuous FPS-style movement while right-clicking
		const Uint64 currentTicks = SDL_GetTicks();

		if (m_lastFrameTicks == 0)
			m_lastFrameTicks = currentTicks;

		float deltaTime = (currentTicks - m_lastFrameTicks) / 1000.0f;
		m_lastFrameTicks = currentTicks;

		// Avoid large jumps after pausing or moving the window
		deltaTime = glm::min(deltaTime, 0.1f);

		if (m_cameraControll)
		{
			const bool* keys = SDL_GetKeyboardState(nullptr);

			float speed = 5.0f;

			// Hold Shift to move faster
			if (SDL_GetModState() & SDL_KMOD_SHIFT)
				speed *= 2.0f;

			const float movement = speed * deltaTime;

			if (keys[SDL_SCANCODE_W])
				m_scene.GetCamera().MoveForward(movement);

			if (keys[SDL_SCANCODE_S])
				m_scene.GetCamera().MoveForward(-movement);

			if (keys[SDL_SCANCODE_A])
				m_scene.GetCamera().MoveSides(-movement);

			if (keys[SDL_SCANCODE_D])
				m_scene.GetCamera().MoveSides(movement);
		}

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
		//Camera movement with keyboard
		if(m_hovered && event.type == SDL_EVENT_KEY_DOWN)
		{
			const float movementSpeed = 0.25f; // Adjust the speed as needed

			switch (event.key.key)
			{
				case SDLK_W:
					m_scene.GetCamera().MoveForward(movementSpeed);
					break;
				case SDLK_S:
					m_scene.GetCamera().MoveForward(-movementSpeed);
					break;
				case SDLK_A:
					m_scene.GetCamera().MoveSides(-movementSpeed);
					break;
				case SDLK_D:
					m_scene.GetCamera().MoveSides(movementSpeed);
					break;
				case SDLK_E:
					m_scene.GetCamera().MoveVertical(movementSpeed);
					break;
				case SDLK_Q:
					m_scene.GetCamera().MoveVertical(-movementSpeed);
					break;
				case SDLK_F:
					// Focus on the selected GameObject if any
					if (m_selection.gameObject != nullptr)
					{
						glm::vec3 targetPosition = 
							m_selection.gameObject->GetTransform().position;

						m_scene.GetCamera().FocusAt(targetPosition);
					}
					break;
				default:
					break;
			}
		}

		// Handle mouse button down event to start camera control when clicking inside the window
		//Start orbiting when Alt + left clic is pressed
		if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
			event.button.button == SDL_BUTTON_LEFT &&
			(SDL_GetModState() & SDL_KMOD_ALT) &&
			m_hovered)
		{
			m_orbiting = true;
			m_lasMouseX = static_cast<float>(event.button.x);
			m_lasMouseY = static_cast<float>(event.button.y);
		}

		//Stop orbiting when the left mouse button is released
		if (event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
			event.button.button == SDL_BUTTON_LEFT)
		{
			m_orbiting = false;
		}

		//Orbit camera while moving the mouse
		if(event.type == SDL_EVENT_MOUSE_MOTION && m_orbiting)
		{
			float mouseX = static_cast<float>(event.motion.x);
			float mouseY = static_cast<float>(event.motion.y);

			float deltaX = mouseX - m_lasMouseX;
			float deltaY = m_lasMouseY - mouseY;

			m_scene.GetCamera().Orbit(deltaX, deltaY);

			m_lasMouseX = mouseX;
			m_lasMouseY = mouseY;
		}
		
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

		if(event.type == SDL_EVENT_MOUSE_WHEEL && m_hovered)
		{
			const float zoomSpeed = 0.5f; // Adjust the zoom speed as needed

			m_scene.GetCamera().Zoom(event.wheel.y * zoomSpeed);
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
			//SDL_Log("Mouse delta : % .2f, % .2f", deltaX, deltaY);
		}
	}

} // namespace BigBoxEditor
