#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <glm/glm.hpp>
#include <nlohmann/json_fwd.hpp>
#include "Scene/Transform.h"
#include "Scene/MeshComponent.h"
#include "Scene/Material.h"
#include "Primitives/PrimitivesType.h"
#include "Scene/CameraComponent.h"


namespace BigBox
{
	class Primitive;
	struct AABB;

	class GameObject
	{
	public:
		explicit GameObject(std::string name);
		GameObject(std::string name, std::unique_ptr<Primitive> primitive);
		GameObject(std::string name, std::shared_ptr<Mesh> mesh);
		~GameObject();

		GameObject(const GameObject&) = delete;
		GameObject& operator=(const GameObject&) = delete;

		GameObject* GetParent() const {
			return m_parent;
		}
		const std::vector<GameObject*>& GetChildren() const {
			return m_children;
		}
		bool SetParent(GameObject* newParent, bool keepWorldTransform = true);
		bool IsDescendantOf(const GameObject* potentialAncestor) const;
		glm::mat4 GetWorldMatrix() const;


		unsigned int GetUID() const {
			return m_uid;
		}
		void SetUID(unsigned int uid) {
			m_uid = uid;
		}

		void SetPrimitiveType(PrimitiveType type) {
			m_primitiveType = type;
		}

		void Save(nlohmann::json& j) const;
		void Load(const nlohmann::json& j);

		const std::string& GetName() const {
			return m_name;
		}

		void SetName(const std::string& name) {
			m_name = name;
		}

		Primitive* GetPrimitive() const {
			return m_primitive.get();
		}

		// Read and modify accessor for the Transform component
		Transform& GetTransform() {
			return m_transform;
		}
		// Read-only accessor for the Transform component:: this is default
		const Transform& GetTransform() const {
			return m_transform;
		}

		MeshComponent& GetMeshComponent() {
			return m_meshComponent;
		}
		const MeshComponent& GetMeshComponent() const {
			return m_meshComponent;
		}

		Material& GetMaterial() {
			return m_material;
		}
		const Material& GetMaterial() const {
			return m_material;
		}

		CameraComponent* GetCameraComponent() {
			return m_camera.get();
		}

		CameraComponent* AddCameraComponent();

		void RemoveCameraComponent() {
			m_camera.reset();
		}

		void Draw(const glm::mat4& view, const glm::mat4& projection);

		bool GetLocalBounds(glm::vec3& outMin, glm::vec3& outMax) const;

		bool GetWorldAABB(AABB& outAABB) const;

	private:
		Transform m_transform;
		MeshComponent m_meshComponent;
		Material m_material;
		std::string m_name;
		std::unique_ptr<Primitive> m_primitive;
		PrimitiveType m_primitiveType = PrimitiveType::Count;
		unsigned int m_uid = 0;
		GameObject* m_parent = nullptr;
		std::vector<GameObject*> m_children;
		std::unique_ptr<CameraComponent> m_camera;
	};
} //namespace BigBox
