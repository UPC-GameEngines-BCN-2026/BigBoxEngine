#include "Editor/Windows/HierarchyWindow.h"

#include <memory>
#include <imgui.h>

//engine includes
#include "Scene/Scene.h"
#include "Scene/GameObject.h"

namespace BigBoxEditor
{
	HierarchyWindow::HierarchyWindow(BigBox::Scene& scene, Selection& selection) : EditorWindow("Hierarchy"), m_scene(scene), m_selection(selection)
	{
	}

	void HierarchyWindow::DrawContent()
	{
		//never delete GameObject inside loop --> store to delete after loop
		BigBox::GameObject* toDelete = nullptr;

		const auto& gameObjects = m_scene.GetGameObjects();
		if (gameObjects.empty())
			ImGui::TextDisabled("No GameObjects in the scene.");

		for (const std::unique_ptr<BigBox::GameObject>& object : gameObjects) {
			BigBox::GameObject* gameObject = object.get();

			//unique imgui id per game object --> CHANGE TO UUID IN THE FUTURE
			ImGui::PushID(gameObject);

			//click to select
			const bool isSelected = (m_selection.gameObject == gameObject);
			if (ImGui::Selectable(gameObject->GetName().c_str(), isSelected)) {
				m_selection.gameObject = gameObject;
			}

			//right click with pop-up for delete
			if (ImGui::BeginPopupContextItem()) {
				m_selection.gameObject = gameObject; //select the object on right click too, like in Unity
				if (ImGui::MenuItem("Delete", "Del")) {
					toDelete = gameObject;
				}
				ImGui::EndPopup();
			}
			ImGui::PopID();
		}

		//click empty --> deselect
		if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered()) {
			m_selection.gameObject = nullptr;
		}

		//use delete key to delete selected object
		if (m_selection.gameObject != nullptr && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Delete, false)) {
			toDelete = m_selection.gameObject;
		}

		//now safe to delete
		if (toDelete != nullptr) {
			if (m_selection.gameObject == toDelete)
				m_selection.gameObject = nullptr; //deselect if the selected object is deleted
			m_scene.DestroyGameObject(toDelete);
		}
	}

}