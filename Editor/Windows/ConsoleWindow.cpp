#include "Editor/Windows/ConsoleWindow.h"

//Engine includes
#include "Core/Log.h"

namespace BigBoxEditor {

	void ConsoleWindow::DrawContent() {

		if (ImGui::Button("Clear"))
			BigBox::Log::Clear();

		ImGui::SameLine();
		ImGui::Checkbox("Auto-scroll", &m_autoScroll);
		ImGui::SameLine();
		m_filter.Draw("Filter", 180.0f);
		ImGui::Separator();

		//we only want the list to scroll, not the buttons of the window
		if (ImGui::BeginChild("LogScroll", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar)) {

			for (const BigBox::LogEntry& entry : BigBox::Log::GetEntries()) {

				if (!m_filter.PassFilter(entry.message.c_str()))
					continue;

				ImVec4 color = ImVec4(1, 1, 1, 1);
				if (entry.level == BigBox::LogLevel::Warning)	color = ImVec4(1.0f, 0.8f, 0.2f, 1.0f);
				if (entry.level == BigBox::LogLevel::Error)		color = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);

				ImGui::TextColored(color, "[%.2f] %s", entry.time, entry.message.c_str());
			}

			//autoscroll only if user is already at the bottom of the logs
			if (m_autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
				ImGui::SetScrollHereY(1.0f);
		}
		ImGui::EndChild();

	}
}