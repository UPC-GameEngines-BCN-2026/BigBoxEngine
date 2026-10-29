#include "Editor/Windows/InspectorWindow.h"
#include <imgui.h>

//engine includes
#include "Scene/GameObject.h"
#include "Scene/Transform.h"
#include "Core/Log.h"

namespace BigBoxEditor {

	InspectorWindow::InspectorWindow(Selection& selection) : EditorWindow("Inspector"), m_selection(selection) {}

	void InspectorWindow::DrawContent() {
		BigBox::GameObject* gameObject = m_selection.gameObject;
		if (gameObject == nullptr) {
			ImGui::Text("No GameObject selected");
			return;
		}
		ImGui::TextUnformatted(gameObject->GetName().c_str());
		ImGui::Separator();

		DrawTransform(*gameObject);
	}

	void InspectorWindow::DrawTransform(BigBox::GameObject& gameObject) {
		if (!ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
			return;
		}
		BigBox::Transform& transform = gameObject.GetTransform();

		//we don't need to point to x, y and z separately, because glm::vec3 (vector type of position and rotation) is a contiguous array of 3 floats
		ImGui::DragFloat3("Position",	&transform.position.x, 0.1f);
		if (ImGui::IsItemDeactivatedAfterEdit())
			BB_LOG("%s positioned at (%.2f, %.2f, %.2f)", m_name, transform.position.x, transform.position.y, transform.position.z);

		ImGui::DragFloat3("Rotation",	&transform.rotation.x, 0.1f);
		if (ImGui::IsItemDeactivatedAfterEdit())
			BB_LOG("%s rotated to (%.2f, %.2f, %.2f)", m_name, transform.rotation.x, transform.rotation.y, transform.rotation.z);
		
		ImGui::DragFloat3("Scale", &transform.scale.x, 0.1f, 0.1f, 100.0f); //we add min and max values to avoid scale being set to 0 or negative, which would make the object disappear and potentially give us problems with shaders
		if (ImGui::IsItemDeactivatedAfterEdit())
			BB_LOG("%s rescaled to (%.2f, %.2f, %.2f)", m_name, transform.scale.x, transform.scale.y, transform.scale.z);

		if (ImGui::Button("Reset Transform")) {
			transform.position = glm::vec3(0.0f, 0.0f, 0.0f);
			transform.rotation = glm::vec3(0.0f, 0.0f, 0.0f);
			transform.scale = glm::vec3(1.0f, 1.0f, 1.0f);
			BB_LOG("%s transforms reset to origin values", m_name);
		}

		/*
		
		Context to understand how transformations work, to ease future work:
		
		DragFloat write to GameObjectt::m_transform;
		next, Scene::Render() will read from GameObject::m_transform 
		and pass it to Primitive::SetPosition, SetRotation and SetScale.
		Primitive::Draw() builds the model matrix from the position, rotation and scale and passes it to the shader. --> object is transformed in the 3D world.
		*/


		ImGui::Text("Position: (%.2f, %.2f, %.2f)", transform.position.x, transform.position.y, transform.position.z);
		ImGui::Text("Rotation: (%.2f, %.2f, %.2f)", transform.rotation.x, transform.rotation.y, transform.rotation.z);
		ImGui::Text("Scale: (%.2f, %.2f, %.2f)",	transform.scale.x, transform.scale.y, transform.scale.z);
	}

} // namespace BigBoxEditor