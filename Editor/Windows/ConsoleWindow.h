#pragma once
#include "Editor/EditorWindow.h"

namespace BigBoxEditor {

	class ConsoleWindow : public EditorWindow {
	public:
		ConsoleWindow() : EditorWindow("Console"){}
	protected:
		void DrawContent() override;
	private:
		bool m_autoScroll = true;
		ImGuiTextFilter m_filter;
	};
}