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
		if(ImGui::SmallButton("Assets##Breadcrumb"))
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

		ImGui::Columns(2, "AssetsColumns", true);
		ImGui::SetColumnWidth(0, 200.0f);

		//Left Panel: Folder Tree
		if (ImGui::TreeNodeEx("Assets##tree", ImGuiTreeNodeFlags_DefaultOpen))
		{
			DrawFolderTree(m_assetsPath);
			ImGui::TreePop();
		}

		ImGui::NextColumn();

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
			if (error)	break;

			const auto& entry = *itinerator;
			const std::string filename = entry.path().filename().string();

			if(entry.is_directory())
			{
				if (ImGui::Selectable((std::string("[Folder] ") + filename).c_str()))
				{
					m_currentPath = entry.path();
				}
			}
			else
			{
				std::string extension = entry.path().extension().string();

				std::string fileType = "[File] ";

				if (extension == ".png" || extension == ".jpg" ||
					extension == ".jpeg" || extension == ".tga")
				{
					fileType = "[Texture] ";
				}
				else if(extension == ".fbx" || extension == ".obj" ||
					extension == ".gltf" || extension == ".glb")
				{
					fileType = "[Model] ";
				}
				else if (extension == ".cpp" || extension == ".h")
				{
					fileType = "[Code] ";
				}

				if (ImGui::Selectable(
					(fileType + filename).c_str(),
					m_selectedAsset == entry.path()))
				{
					m_selectedAsset = entry.path();
				}
			}
		}

		//Selected Assets Info
		ImGui::Separator();

		if (!m_selectedAsset.empty())
		{
			ImGui::Text("Selected Asset:");
			ImGui::Text("%s", m_selectedAsset.filename().string().c_str());
			ImGui::Text("Path: %s", m_selectedAsset.string().c_str());
		}

		ImGui::Columns(1);
	}

	void AssetsWindow::DrawFolderTree(const std::filesystem::path& path)
	{
		std::error_code error;

		for (const auto& entry : std::filesystem::directory_iterator(path, error))
		{
			if (error) break;

			if (!entry.is_directory()) continue;

			std::string folderName = entry.path().filename().string();

			if (ImGui::TreeNode(folderName.c_str()))
			{
				if (ImGui::Selectable(folderName.c_str(), m_currentPath == entry.path()))
				{
					m_currentPath = entry.path();
				}

				DrawFolderTree(entry.path());
				ImGui::TreePop();
			}
		}
	}
}