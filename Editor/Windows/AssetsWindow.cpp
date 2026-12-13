#include "AssetsWindow.h"

#include <imgui.h>
#include <fstream>
#include <nlohmann/json.hpp>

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

			std::string extension = m_selectedAsset.extension().string();

			//Texture import settings
			if (extension == ".png" || extension == ".jpg" ||
				extension == ".jpeg" || extension == ".tga")
			{
				ImGui::Separator();
				ImGui::Text("Texture Import Settings:");

				const char* minFilters[] = {
					"Nearest",
					"Linear",
					"Nearest Mipmap Nearest",
					"Linear Mipmap Nearest",
					"Nearest Mipmap Linear",
					"Linear Mipmap Linear"
				};
				const char* magFilters[] = {
					"Nearest",
					"Linear"
				};
				const char* wrapModes[] = {
					"Repeat",
					"Clamp to Edge",
					"Mirrored Repeat"
				};

				ImGui::Combo("Min Filter", &m_minFilter, minFilters, IM_ARRAYSIZE(minFilters));
				ImGui::Combo("Mag Filter", &m_magFilter, magFilters, IM_ARRAYSIZE(magFilters));
				ImGui::Combo("Wrapping", &m_wrapMode, wrapModes, IM_ARRAYSIZE(wrapModes));

				ImGui::Checkbox("Flip X", &m_flipX);
				ImGui::Checkbox("Flip Y", &m_flipY);
				ImGui::Separator();

				if (ImGui::Button("Save Import Settings"))
				{
					nlohmann::json meta;

					meta["minFilter"] = m_minFilter;
					meta["magFilter"] = m_magFilter;
					meta["wrapMode"] = m_wrapMode;
					meta["flipX"] = m_flipX;
					meta["flipY"] = m_flipY;

					std::string metaPath = m_selectedAsset.string() + ".meta";
					std::ofstream metaFile(metaPath);

					if (metaFile.is_open())
					{
						metaFile << meta.dump(4);
						metaFile.close();

						ImGui::Text("Settings Saved");
					}
					else ImGui::Text("Error Saving Settings");
				}
			}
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