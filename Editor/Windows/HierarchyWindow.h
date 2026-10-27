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
	};

} // namespace BigBoxEditor
