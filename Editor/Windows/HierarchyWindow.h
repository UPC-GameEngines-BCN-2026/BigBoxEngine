#pragma once

#include "Editor/EditorWindow.h"
#include "Editor/Selection.h"

namespace BigBox { class Scene; }

namespace BigBoxEditor
{
	class HierarchyWindow : public EditorWindow
	{
	public:
		HierarchyWindow(BigBox::Scene& scene, Selection& selection);

	protected:
		void DrawContent() override;

	private:
		BigBox::Scene& m_scene;
		Selection& m_selection;

		void DrawGameObjectNode(BigBox::GameObject* gameObject, BigBox::GameObject* &toDelete);

		bool m_hasPendingReparent = false;
		bool m_hasPendingCreate = false;
		BigBox::GameObject* m_createParent = nullptr;
		BigBox::GameObject* m_dragged = nullptr;
		BigBox::GameObject* m_dropTarget = nullptr;

	};

} // namespace BigBoxEditor
