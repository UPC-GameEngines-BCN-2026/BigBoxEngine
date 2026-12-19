#include "Editor/Windows/HierarchyWindow.h"

#include <memory>
#include <imgui.h>
#include <algorithm>

//engine includes
#include "Scene/Scene.h"
#include "Scene/GameObject.h"
#include "Core/Log.h"


namespace BigBoxEditor
{
	static const char* GAMEOBJECT_PAYLOAD = "GAMEOBJECT";

	HierarchyWindow::HierarchyWindow(BigBox::Scene& scene, Selection& selection) : EditorWindow("Hierarchy"), m_scene(scene), m_selection(selection)
	{
	}

	void HierarchyWindow::DrawGameObjectNode(BigBox::GameObject* gameObject, BigBox::GameObject* &toDelete)
	{
		ImGui::PushID(gameObject);
		ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
	
		if (m_selection.gameObject == gameObject) {
			flags |= ImGuiTreeNodeFlags_Selected;
		}
		if (gameObject->GetChildren().empty()) {
			flags |= ImGuiTreeNodeFlags_Leaf;
		}

		const bool nodeOpen = ImGui::TreeNodeEx(gameObject->GetName().c_str(), flags);

		//click to select
		if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
			m_selection.gameObject = gameObject;
		}
		//right click with pop-up: create child / delete
		if (ImGui::BeginPopupContextItem()) {
			m_selection.gameObject = gameObject; //select the object on right click
			if (ImGui::MenuItem("Create Empty Child")) {
				m_hasPendingCreate = true;
				m_createParent = gameObject;
			}
			ImGui::Separator();
			if (ImGui::MenuItem("Delete", "Del")) {
				toDelete = gameObject;
			}
			ImGui::EndPopup();
		}

		//drag and drop
		if (ImGui::BeginDragDropSource()) {
			ImGui::SetDragDropPayload(GAMEOBJECT_PAYLOAD, &gameObject, sizeof(BigBox::GameObject*));
			ImGui::Text("%s", gameObject->GetName().c_str());
			ImGui::EndDragDropSource();
		}
		//drop target
		if (ImGui::BeginDragDropTarget()) {
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(GAMEOBJECT_PAYLOAD)) {
				BigBox::GameObject* dragged = *(BigBox::GameObject**)payload->Data;
				if (dragged != gameObject && !dragged->IsDescendantOf(gameObject)) {
					m_dragged = dragged;
					m_dropTarget = gameObject;
					m_hasPendingReparent = true;
				}
			}
			ImGui::EndDragDropTarget();
		}
		if (nodeOpen) {
			for (BigBox::GameObject* child :gameObject->GetChildren()) {
				DrawGameObjectNode(child, toDelete);
			}
			ImGui::TreePop();
		}
		ImGui::PopID();
	}




	void HierarchyWindow::DrawContent()
	{
		//never delete GameObject inside loop --> store to delete after loop
		BigBox::GameObject* toDelete = nullptr;

		const auto& gameObjects = m_scene.GetGameObjects();
		if (gameObjects.empty())
			ImGui::TextDisabled("No GameObjects in the scene.");

		for (const std::unique_ptr<BigBox::GameObject>& object : gameObjects)
			if (object->GetParent() == nullptr)
				DrawGameObjectNode(object.get(), toDelete);

		ImVec2 emptySpace = ImGui::GetContentRegionAvail();
		emptySpace.y = std::max(emptySpace.y, 20.0f);
		ImGui::Dummy(emptySpace);
		if (ImGui::BeginDragDropTarget()) {
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(GAMEOBJECT_PAYLOAD)) {
				m_dragged = *static_cast<BigBox::GameObject* const*>(payload->Data);
				m_dropTarget = nullptr;
				m_hasPendingReparent = true;
			}
			ImGui::EndDragDropTarget();
		}

		if (m_hasPendingReparent) {
			m_hasPendingReparent = false;
			const char* name = m_dragged->GetName().c_str();
			if (m_dragged->SetParent(m_dropTarget)) {
				if (m_dropTarget != nullptr)
					BB_LOG("%s is now a child of %s", name, m_dropTarget->GetName().c_str());
				else
					BB_LOG("%s is now a root object", name);
			}
			else if (m_dropTarget != nullptr && m_dropTarget != m_dragged->GetParent()) {
				BB_WARN("Can't make %s a child of %s", name, m_dropTarget->GetName().c_str());
			}
		}
		//right click on empty space --> create menu
		if (ImGui::BeginPopupContextWindow("HierarchyContextMenu", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
			if (ImGui::MenuItem("Create Empty")) {
				m_hasPendingCreate = true;
				m_createParent = nullptr;
			}
			if (ImGui::MenuItem("Create Empty Child", nullptr, false, m_selection.gameObject != nullptr)) {
				m_hasPendingCreate = true;
				m_createParent = m_selection.gameObject;
			}
			ImGui::EndPopup();
		}
		//now safe to create (we're outside the tree loop)
		if (m_hasPendingCreate) {
			m_hasPendingCreate = false;
			m_selection.gameObject = m_scene.CreateEmpty(m_createParent); //select the new object
			m_createParent = nullptr;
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
			BigBox::GameObject* selected = m_selection.gameObject;
			if (selected != nullptr && (selected == toDelete || selected->IsDescendantOf(toDelete)))
				m_selection.gameObject = nullptr; //deselect if the selected object is deleted
			m_scene.DestroyGameObject(toDelete);
		}
	}

}// namespace BigBoxEditor