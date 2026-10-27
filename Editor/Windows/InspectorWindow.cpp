#include "Editor/Windows/InspectorWindow.h"
#include <imgui.h>

#include "Scene/GameObject.h"
#include "Scene/Transform.h"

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
		const BigBox::Transform& transform = gameObject.GetTransform();

		ImGui::Text("Position: (%.2f, %.2f, %.2f)", transform.position.x, transform.position.y, transform.position.z);
		ImGui::Text("Rotation: (%.2f, %.2f, %.2f)", transform.rotation.x, transform.rotation.y, transform.rotation.z);
	}

} // namespace BigBoxEditor