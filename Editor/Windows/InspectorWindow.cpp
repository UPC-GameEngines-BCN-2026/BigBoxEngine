#include "Editor/Windows/InspectorWindow.h"
#include <imgui.h>

#include <cstdint>

//engine includes
#include "Render/Mesh.h"
#include "Render/Texture.h"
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

		if (gameObject->GetMeshComponent().mesh != nullptr) {
			DrawMesh(*gameObject);
			DrawMaterial(*gameObject);
		}
	}

	void InspectorWindow::DrawMesh(BigBox::GameObject& gameObject) {
		if (!ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen)) {
			return;
		}
		BigBox::MeshComponent& meshComponent = gameObject.GetMeshComponent();
		const BigBox::Mesh& mesh = *meshComponent.mesh;

		ImGui::Text("Name: %s", mesh.GetName().c_str());
		ImGui::Text("Vertices: %d", mesh.GetVertexCount());
		ImGui::Text("Triangles: %d", mesh.GetTriangleCount());
		ImGui::Text("Normals: %s  UVs: %s  Colors: %s",
			mesh.HasNormals() ? "yes" : "no",
			mesh.HasTexCoords() ? "yes" : "no",
			mesh.HasColors() ? "yes" : "no");

		ImGui::Checkbox("Vertex normals", &meshComponent.showVertexNormals);
		ImGui::SameLine();
		ImGui::Checkbox("Face normals", &meshComponent.showFaceNormals);
	}

	void InspectorWindow::DrawMaterial(BigBox::GameObject& gameObject) {
		if (!ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen)) {
			return;
		}
		BigBox::Material& material = gameObject.GetMaterial();

		ImGui::ColorEdit3("Color", &material.color.x);
		ImGui::Checkbox("Use checkers texture", &material.useCheckers);

		BigBox::Texture* albedo = material.albedo.get();
		if (albedo == nullptr) {
			ImGui::TextDisabled("No albedo texture. Drop a PNG/DDS file on the window");
			return;
		}

		ImGui::TextWrapped("Albedo: %s", albedo->GetPath().c_str());
		ImGui::Text("Size: %d x %d", albedo->GetWidth(), albedo->GetHeight());

		const char* filters[] = { "Nearest", "Linear", "Nearest Mipmap Nearest", "Linear Mipmap Nearest", "Nearest Mipmap Linear", "Linear Mipmap Linear" };
		int minFilter = (int)albedo->GetMinFilter();
		if (ImGui::Combo("Min filter", &minFilter, filters, 6))
			albedo->SetMinFilter((BigBox::TextureFilter)minFilter);

		bool magNearest = albedo->GetMagFilter() == BigBox::TextureFilter::Nearest;
		if (ImGui::Checkbox("Nearest mag filter (pixelated)", &magNearest))
			albedo->SetMagFilter(magNearest ? BigBox::TextureFilter::Nearest : BigBox::TextureFilter::Linear);

		const float previewSize = 128.0f;
		ImGui::Image((ImTextureID)(intptr_t)albedo->GetId(), ImVec2(previewSize, previewSize), ImVec2(0, 1), ImVec2(1, 0));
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