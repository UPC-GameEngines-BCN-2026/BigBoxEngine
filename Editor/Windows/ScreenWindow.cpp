#include "Editor/Windows/ScreenWindow.h"
#include<glm/glm.hpp>
#include <sdl3/SDL.h>
#include <imgui.h>
#include <ImGuizmo.h>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Core/Log.h"
#include "Scene/GameObject.h"

namespace BigBoxEditor
{

	ScreenWindow::ScreenWindow(BigBox::Scene& scene, Selection& selection)
		:EditorWindow("Screen"),
		m_scene(scene),
		m_selection(selection)
	{
	}

	static const char* ScreenToolToName(ScreenTool tool)
	{
		switch (tool)
		{
			case ScreenTool::Navigate: return "Navigate";
			case ScreenTool::Translate: return "Translate";
			case ScreenTool::Rotate: return "Rotate";
			case ScreenTool::Scale: return "Scale";
		}
		return "";
	}

	void ScreenWindow::SetTool(ScreenTool tool)
	{
		if (m_tool == tool)
			return;
		m_tool = tool;
		BB_LOG("Screen tool changed to %s", ScreenToolToName(tool));
	}

	void ScreenWindow::HandleToolShortcuts() {
		if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
			return;

		if (ImGui::IsKeyPressed(ImGuiKey_M, false)) SetTool(ScreenTool::Navigate);
		if (ImGui::IsKeyPressed(ImGuiKey_T, false)) SetTool(ScreenTool::Translate);
		if (ImGui::IsKeyPressed(ImGuiKey_R, false)) SetTool(ScreenTool::Rotate);
		if (ImGui::IsKeyPressed(ImGuiKey_K, false)) SetTool(ScreenTool::Scale);
	}

	void ScreenWindow::DrawGizmo(const ImVec2& imagePos, const ImVec2& imageSize) {

		BigBox::GameObject* gameObject = m_selection.gameObject;
		if (gameObject == nullptr || m_tool == ScreenTool::Navigate) {
			m_wasUsingGizmo = false;
			return;
		}

		ImGuizmo::OPERATION operation;
		if (m_tool == ScreenTool::Translate)	operation = ImGuizmo::TRANSLATE;
		if (m_tool == ScreenTool::Rotate)		operation = ImGuizmo::ROTATE;
		if (m_tool == ScreenTool::Scale)		operation = ImGuizmo::SCALE;

		ImGuizmo::SetOrthographic(false);
		ImGuizmo::SetDrawlist(); //draw in the current window, on top of every other image
		ImGuizmo::SetRect(imagePos.x, imagePos.y, imageSize.x, imageSize.y);
		ImGuizmo::Enable(!ImGui::GetIO().KeyAlt && !m_cameraControll); //disable gizmo when alt is pressed (orbit camera) or when moving the camera with WASD

		BigBox::Camera& camera = m_scene.GetCamera();
		const glm::mat4& view = camera.GetViewMatrix();
		const glm::mat4& projection = camera.GetProjectionMatrix();

		BigBox::Transform& transform = gameObject->GetTransform();
		glm::mat4 model = gameObject->GetWorldMatrix();

		//hold ctrl to snap to grid
		float snap[3] = { 0.5f, 0.5f, 0.5f };
		if (m_tool == ScreenTool::Rotate)
			snap[0] = snap[1] = snap[2] = 15.0f; //snap to 15 degrees when rotating
		if (m_tool == ScreenTool::Scale)
			snap[0] = snap[1] = snap[2] = 0.1f; //snap to 0.1 when scaling
		const float* snapValues = ImGui::GetIO().KeyCtrl ? snap : nullptr;

		if (ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), operation, ImGuizmo::LOCAL, glm::value_ptr(model), nullptr, snapValues)) {
			
			//world->local
			BigBox::GameObject* parent = gameObject->GetParent();
			const glm::mat4 local = (parent != nullptr) ? glm::inverse(parent->GetWorldMatrix()) * model : model;

			BigBox::Transform decomposed;
			decomposed.SetTransformMatrix(local);

			if (m_tool == ScreenTool::Translate)	transform.position = decomposed.position;
			else if (m_tool == ScreenTool::Rotate)	transform.rotation = decomposed.rotation;
			else if (m_tool == ScreenTool::Scale)	transform.scale = decomposed.scale;


		}

		//logs
		const bool usingGizmo = ImGuizmo::IsUsing();
		if (m_wasUsingGizmo && !usingGizmo) {
			const char* name = gameObject->GetName().c_str();
			if (m_tool == ScreenTool::Translate)
				BB_LOG("Moved GameObject %s to position (%.2f, %.2f, %.2f)", name, transform.position.x, transform.position.y, transform.position.z);
			else if (m_tool == ScreenTool::Rotate)
				BB_LOG("Rotated GameObject %s to rotation (%.2f, %.2f, %.2f)", name, transform.rotation.x, transform.rotation.y, transform.rotation.z);
			else if (m_tool == ScreenTool::Scale)
				BB_LOG("Scaled GameObject %s to scale (%.2f, %.2f, %.2f)", name, transform.scale.x, transform.scale.y, transform.scale.z);
		}
		m_wasUsingGizmo = usingGizmo;
	}


	void ScreenWindow::DrawToolbar()
	{
		const ScreenTool tools[] = { ScreenTool::Navigate, ScreenTool::Translate, ScreenTool::Rotate, ScreenTool::Scale };
		const char* toolNames[] = { "Navigate (M)", "Translate (T)", "Rotate (R)", "Scale (K)" };

		for (int i = 0; i < 4; ++i)
		{
			const bool active = (m_tool == tools[i]);
			if (active)
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.2f, 1.0f)); // Active button color

			if (ImGui::Button(toolNames[i]))
				SetTool(tools[i]);

			if (active)
				ImGui::PopStyleColor();
			if (i < 3) ImGui::SameLine();
		}

		ImGui::SameLine();
		if (ImGui::Button("Culling / Debug"))
			ImGui::OpenPopup("CullingOptions");
		if (ImGui::BeginPopup("CullingOptions"))
		{
			BigBox::SceneDebugSettings& debug = m_scene.GetDebugSettings();
			ImGui::Checkbox("Frustum culling", &debug.frustumCulling);
			ImGui::Checkbox("Use octree", &debug.useOctree);
			ImGui::Checkbox("Cull scene view with game camera", &debug.cullWithGameCamera);
			ImGui::Separator();
			ImGui::Checkbox("Draw bounding boxes", &debug.drawBoundingBoxes);
			ImGui::Checkbox("Draw game camera frustum", &debug.drawGameCameraFrustum);
			ImGui::Checkbox("Draw octree", &debug.drawOctree);
			ImGui::EndPopup();
		}
		ImGui::SameLine();
		ImGui::Text("Drawn: %d / %d", m_scene.GetDrawnCount(), static_cast<int>(m_scene.GetGameObjects().size()));


	}

	void ScreenWindow::HandleMouseInput(const ImVec2& imagePos, const ImVec2& imageSize, bool imageHovered, bool gizmoVisible) {

		const ImGuiIO& io = ImGui::GetIO();
		if (!imageHovered || !ImGui::IsMouseClicked(ImGuiMouseButton_Left) || io.KeyAlt) //alt + click = orbit camera, so we don't want to select objects in that case
			return;

		if (gizmoVisible && (ImGuizmo::IsOver() || ImGuizmo::IsUsing()))
			return; // Don't select objects if the gizmo is visible

		const ImVec2 mousePos = ImGui::GetMousePos();
		const float ndcX = 2.0f * (mousePos.x - imagePos.x) / imageSize.x  - 1.0f;
		const float ndcY = 1.0f - 2.0f * (mousePos.y - imagePos.y) / imageSize.y;

		BigBox::Camera& camera = m_scene.GetCamera();
		const glm::mat4 invViewProj = glm::inverse(camera.GetProjectionMatrix() * camera.GetViewMatrix());
		glm::vec4 nearPoint = invViewProj * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
		glm::vec4 farPoint = invViewProj * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);
		nearPoint /= nearPoint.w; //perspective divide
		farPoint /= farPoint.w;

		const glm::vec3 rayOrigin = glm::vec3(nearPoint);
		const glm::vec3 rayDirection = glm::normalize(glm::vec3(farPoint) - rayOrigin);

		BigBox::GameObject* hit = m_scene.Raycast(rayOrigin, rayDirection);
		if (hit != m_selection.gameObject) {
			m_selection.gameObject = hit; //clicking empty space disselects
			if (hit != nullptr)
				BB_LOG("Selected GameObject: %s", hit->GetName().c_str());
		}
	}



	void ScreenWindow::DrawContent()
	{
		m_hovered = ImGui::IsWindowHovered();

		DrawToolbar();
		HandleToolShortcuts();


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

		const ImVec2 imagePos = ImGui::GetItemRectMin();
		const bool imageHovered = ImGui::IsItemHovered();

		DrawGizmo(imagePos, availableSize);
		const bool gizmoVisible = (m_selection.gameObject != nullptr && m_tool != ScreenTool::Navigate);
		HandleMouseInput(imagePos, availableSize, imageHovered, gizmoVisible);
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
							glm::vec3(m_selection.gameObject->GetWorldMatrix()[3]);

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
