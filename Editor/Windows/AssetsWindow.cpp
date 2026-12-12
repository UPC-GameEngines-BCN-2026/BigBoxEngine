#include "AssetsWindow.h"

#include <imgui.h>

namespace BigBoxEditor
{
	AssetsWindow::AssetsWindow()
		: EditorWindow("Assets")
	{
		m_assetsPath = std::filesystem::current_path() / "Assets";
		m_currentPath = m_assetsPath;
	}

	void AssetsWindow::DrawContent()
	{
		//Navigate back to parent folder
		if (m_currentPath != m_assetsPath)
		{
			if(ImGui::Button("Back"))
			{
				m_currentPath = m_currentPath.parent_path();
			}
		}
		ImGui::Separator();

		//Display current folder
		//Navigation Bar
		if(ImGui::SmallButton("Assets"))
		{
			m_currentPath = m_assetsPath;
		}

		if(m_currentPath != m_assetsPath)
		{
			std::filesystem::path relativePath = m_currentPath.lexically_relative(m_assetsPath);

			std::filesystem::path accumulatedPath = m_assetsPath;

			for (const auto& folder : relativePath)
			{
				ImGui::SameLine();
				ImGui::TextUnformatted(">");
				ImGui::SameLine();

				accumulatedPath /= folder;

				std::string folderName = folder.string();
				ImGui::PushID(accumulatedPath.string().c_str());

				if(ImGui::SmallButton(folderName.c_str()))
				{
					m_currentPath = accumulatedPath;
				}
				ImGui::PopID();
			}
		}
		ImGui::Separator();

		std::error_code error;
		std::filesystem::directory_iterator itinerator(m_currentPath, error);
		std::filesystem::directory_iterator end;

		if(error)
		{
			ImGui::Text("Could not open folder.");
			return;
		}

		for (; itinerator != end; itinerator.increment(error))
		{
			if (error)
			{
				break;
			}

			const auto& entry = *itinerator;
			const std::string filename = entry.path().filename().string();

			if(entry.is_directory())
			{
				if (ImGui::Selectable((std::string("[Folder} ") + filename).c_str()))
				{
					m_currentPath = entry.path();
				}
			}
			else
			{
				ImGui::Selectable((std::string("[File} ") + filename).c_str());
			}
		}
	}
}