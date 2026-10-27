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

		void DrawTransform(BigBox::GameObject& gameObject);
		Selection& m_selection;
	};
} // namespace BigBoxEditor