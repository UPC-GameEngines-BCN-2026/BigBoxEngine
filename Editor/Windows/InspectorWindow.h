#pragma once

#include "Editor/EditorWindow.h"
#include "Editor/Selection.h"

namespace BigBox { class GameObject; }

namespace BigBoxEditor
{
	class InspectorWindow : public EditorWindow
	{
	public:
		explicit InspectorWindow(Selection& selection);
	protected:
		void DrawContent() override;
	private:

		void DrawCamera(BigBox::GameObject& gameObject);
		void DrawTransform(BigBox::GameObject& gameObject);
		void DrawMesh(BigBox::GameObject& gameObject);
		void DrawMaterial(BigBox::GameObject& gameObject);
		Selection& m_selection;
	};
} // namespace BigBoxEditor