#include "AssetsWindow.h"
#include "Render/Texture.h"

#include <imgui.h>
#include <fstream>
#include <nlohmann/json.hpp>
#include <functional>
#include <utility>



namespace BigBoxEditor
{
	AssetsWindow::AssetsWindow(std::function<void(const std::string&,
												  const BigBox::ModelImportSettings&)> onImportModel)
		: EditorWindow("Assets"),
		m_onImportModel(std::move(onImportModel))
	{
		m_assetsPath = std::filesystem::path(BIGBOX_PROJECT_ROOT) / "Assets";
		m_currentPath = m_assetsPath;
	}

	bool AssetsWindow::ImportDroppedFile(const std::string& sourcePath)
	{
		std::filesystem::path source = sourcePath;
		std::filesystem::path destination = m_currentPath / source.filename();

		// Avoid importing a file over an existing one
		if (!std::filesystem::exists(source) ||
			std::filesystem::exists(destination))
		{
			BB_WARN("File could not be imported: %s", sourcePath.c_str());
			return false;
		}

		std::error_code error;

		std::filesystem::copy_file(
			source,
			destination,
			std::filesystem::copy_options::none,
			error);

		if (error)
		{
			BB_ERROR("Failed to copy asset: %s", error.message().c_str());
			return false;
		}

		// Create default import settings
		nlohmann::json meta;

		std::string extension = destination.extension().string();

		if (extension == ".png" || extension == ".jpg" ||
			extension == ".jpeg" || extension == ".tga")
		{
			meta["minFilter"] = 5;
			meta["magFilter"] = 1;
			meta["wrapMode"] = 0;
			meta["flipX"] = false;
			meta["flipY"] = false;
			meta["useLibrary"] = true;
		}
		else if (extension == ".fbx" || extension == ".obj" ||
			extension == ".gltf" || extension == ".glb")
		{
			meta["globalScale"] = 1.0f;
			meta["axis"] = 0;
			meta["ignoreCameras"] = false;
			meta["ignoreLights"] = false;
			meta["useLibrary"] = false;
		}

		std::ofstream metaFile(destination.string() + ".meta");

		if (!metaFile.is_open())
		{
			std::filesystem::remove(destination, error);
			BB_ERROR("Could not create asset meta file");
			return false;
		}

		metaFile << meta.dump(4);
		metaFile.close();

		// Generate the imported texture inside Library
		if (extension == ".png" || extension == ".jpg" ||
			extension == ".jpeg" || extension == ".tga" ||
			extension == ".dds" || extension == ".bmp")
		{
			BigBox::TextureImportSettings settings =
				BigBox::Texture::LoadImportSettings(destination.string());

			/*if (!BigBox::Texture::ImportToLibrary(destination.string(), settings))
			{
				BB_ERROR("Could not generate texture in Library: %s",
					destination.string().c_str());
			}*/
			bool imported = BigBox::Texture::ImportToLibrary(
				destination.string(), settings);

			BB_LOG("Texture Library import result: %s",
				imported ? "SUCCESS" : "FAILED");
		}

		BB_LOG("Asset imported successfully: %s", destination.string().c_str());
		return true;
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

					//Reset to default settings
					m_minFilter = 5;
					m_magFilter = 1;
					m_wrapMode = 0;
					m_flipX = false;
					m_flipY = false;
					m_useLibrary = true;

					std::string metaPath = m_selectedAsset.string() + ".meta";
					std::ifstream metaFile(metaPath);

					if (metaFile.is_open())
					{
						nlohmann::json meta =
							nlohmann::json::parse(metaFile, nullptr, false);

						if (!meta.is_discarded())
						{
							if (meta.contains("minFilter") && meta["minFilter"].is_number_integer())
								m_minFilter = meta["minFilter"].get<int>();

							if (meta.contains("magFilter") && meta["magFilter"].is_number_integer())
								m_magFilter = meta["magFilter"].get<int>();

							if (meta.contains("wrapMode") && meta["wrapMode"].is_number_integer())
								m_wrapMode = meta["wrapMode"].get<int>();

							if (meta.contains("flipX") && meta["flipX"].is_boolean())
								m_flipX = meta["flipX"].get<bool>();

							if (meta.contains("flipY") && meta["flipY"].is_boolean())
								m_flipY = meta["flipY"].get<bool>();

							if (meta.contains("useLibrary") && meta["useLibrary"].is_boolean())
								m_useLibrary = meta["useLibrary"].get<bool>();
						}
					}

					//Png from Fbx

					m_globalScale = 1.0f;
					m_axis = 0;
					m_ignoreCameras = false;
					m_ignoreLights = false;
					m_modelUseLibrary = false;

					// Load model settings from meta file
					if (extension == ".fbx" || extension == ".obj" ||
						extension == ".gltf" || extension == ".glb")
					{
						std::string metaPath = m_selectedAsset.string() + ".meta";
						std::ifstream metaFile(metaPath);

						if (metaFile.is_open())
						{
							nlohmann::json meta =
								nlohmann::json::parse(metaFile, nullptr, false);

							if (!meta.is_discarded())
							{
								if (meta.contains("globalScale") && meta["globalScale"].is_number())
									m_globalScale = meta["globalScale"].get<float>();

								if (meta.contains("axis") && meta["axis"].is_number_integer())
									m_axis = meta["axis"].get<int>();

								if (meta.contains("ignoreCameras") && meta["ignoreCameras"].is_boolean())
									m_ignoreCameras = meta["ignoreCameras"].get<bool>();

								if (meta.contains("ignoreLights") && meta["ignoreLights"].is_boolean())
									m_ignoreLights = meta["ignoreLights"].get<bool>();

								if (meta.contains("useLibrary") && meta["useLibrary"].is_boolean())
									m_modelUseLibrary = meta["useLibrary"].get<bool>();
							}
						}
					}
				}
			}
		}

		if (m_currentPath != m_assetsPath)
		{
			if (ImGui::Button("Delete Current Folder"))
			{
				m_selectedAsset = m_currentPath;
				ImGui::OpenPopup("Delete Asset?");
			}
		}

		//Selected Assets Info
		ImGui::Separator();

		if (!m_selectedAsset.empty())
		{
			ImGui::Text("Selected Asset:");
			ImGui::Text("%s", m_selectedAsset.filename().string().c_str());

			if (ImGui::Button("Delete Asset"))
			{
				ImGui::OpenPopup("Delete Assets");
			}

			if (ImGui::BeginPopupModal("Delete Assets", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				ImGui::Text("Are you sure you want ti delete this asset?");

				if (ImGui::Button("Yes"))
				{
					// Release directory iterator before deleting files
					itinerator = end;
					DeleteSelectedAsset();
					ImGui::CloseCurrentPopup();
				}

				ImGui::SameLine();

				if (ImGui::Button("Cancel"))
				{
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}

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
				ImGui::Text("Texture Source");

				const char* sources[] = {
					"Assets (Original)",
					"Library (Imported)"
				};

				int selectedSource = m_useLibrary ? 1 : 0;

				if (ImGui::Combo("Source", &selectedSource, sources, IM_ARRAYSIZE(sources)))
				{
					m_useLibrary = (selectedSource == 1);
				}

				if (ImGui::Button("Save Import Settings"))
				{
					nlohmann::json meta;

					meta["minFilter"] = m_minFilter;
					meta["magFilter"] = m_magFilter;
					meta["wrapMode"] = m_wrapMode;
					meta["flipX"] = m_flipX;
					meta["flipY"] = m_flipY;
					meta["useLibrary"] = m_useLibrary;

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

			//Png from Fbx

			if (extension == ".fbx" || extension == ".obj" ||
				extension == ".gltf" || extension == ".glb")
			{
				ImGui::Separator();
				ImGui::Text("Model Import Settings");

				ImGui::DragFloat("Global Scale", &m_globalScale, 0.1f, 0.01f, 100.f);

				const char* axes[] = {
					"Y Up",
					"Z Up"
				};

				ImGui::Combo("Axis", &m_axis, axes, IM_ARRAYSIZE(axes));

				ImGui::Checkbox("Ignore Cameras", &m_ignoreCameras);
				ImGui::Checkbox("Ignore Lights", &m_ignoreLights);
				ImGui::Separator();

				ImGui::Text("Model Source");

				const char* modelSources[] = {
					"Assets (Original)",
					"Library (Imported)"
				};

				int selectedModelSource = m_modelUseLibrary ? 1 : 0;

				if (ImGui::Combo("Source", &selectedModelSource,
					modelSources, IM_ARRAYSIZE(modelSources)))
				{
					m_modelUseLibrary = (selectedModelSource == 1);
				}

				if (ImGui::Button("Save Import Settings"))
				{
					nlohmann::json meta;

					meta["globalScale"] = m_globalScale;
					meta["axis"] = m_axis;
					meta["ignoreCameras"] = m_ignoreCameras;
					meta["ignoreLights"] = m_ignoreLights;
					meta["useLibrary"] = m_modelUseLibrary;

					std::string metaPath = m_selectedAsset.string() + ".meta";

					std::ofstream metaFile(metaPath);

					if (metaFile.is_open())
					{
						metaFile << meta.dump(4);
						metaFile.close();

						ImGui::Text("Settings saved!");
					}
					else
					{
						ImGui::Text("Error saving settings!");
					}
				}
				
				ImGui::Separator();

				if (ImGui::Button("Import Model"))
				{
					BigBox::ModelImportSettings settings;

					settings.globalScale = m_globalScale;
					settings.axis = m_axis;
					settings.ignoreCameras = m_ignoreCameras;
					settings.ignoreLights = m_ignoreLights;
					settings.useLibrary = m_modelUseLibrary;

					if (m_onImportModel) 
					{
						m_onImportModel(m_selectedAsset.string(), settings);
					}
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

	void AssetsWindow::DeleteSelectedAsset()
	{
		if (m_selectedAsset.empty()) return;

		std::error_code error;

		std::filesystem::path targetPath = m_selectedAsset;

		//Get the asset path relative to assets
		std::filesystem::path relativePath =
			m_selectedAsset.lexically_relative(m_assetsPath);

		if (relativePath.empty() || *relativePath.begin() == "..")
			return;

		//Never delete the Assets root folder
		if (targetPath == m_assetsPath) return;

		bool isFolder = std::filesystem::is_directory(targetPath);

		//Determine the corresponding Library path
		std::filesystem::path libraryPath =
			m_assetsPath.parent_path() / "Library" / relativePath;

		//Imported textures --> stored as PNG
		if (!isFolder)
		{
			std::string extension = m_selectedAsset.extension().string();

			if (extension == ".png" || extension == ".jpg" ||
				extension == ".jpeg" || extension == ".tga" ||
				extension == ".dds" || extension == ".bmp")
			{
				libraryPath.replace_extension(".png");
			}
		}

		//Remember parent folder before deleteing
		std::filesystem::path parentPath = targetPath.parent_path();

		// Delete asset or entire folder
		error.clear();

		uintmax_t deletedItems = 0;

		if (isFolder)
			deletedItems = std::filesystem::remove_all(targetPath, error);
		else
		{
			if (std::filesystem::remove(targetPath, error))
				deletedItems = 1;
		}

		BB_LOG("Attempting to delete: %s", targetPath.string().c_str());
		BB_LOG("Directory exists before deletion: %s",
			std::filesystem::exists(targetPath) ? "YES" : "NO");

		if (error)
		{
			BB_ERROR("Could not delete asset: %s", error.message().c_str());
			return;
		}

		BB_LOG("Directory exists after deletion: %s",
			std::filesystem::exists(targetPath) ? "YES" : "NO");

		if (deletedItems == 0)
		{
			BB_ERROR("No files were deleted from: %s", targetPath.string().c_str());
			return;
		}

		// Delete original meta file
		if (!isFolder)
		{
			error.clear();
			std::filesystem::remove(targetPath.string() + ".meta", error);
		}

		// Delete corresponding Library resource
		error.clear();

		if (isFolder)
			std::filesystem::remove_all(libraryPath, error);
		else
			std::filesystem::remove(libraryPath, error);

		if (error)
		{
			BB_ERROR("Could not delete Library resource: %s",
				error.message().c_str());
		}

		// Delete Library meta file
		if (!isFolder)
		{
			error.clear();
			std::filesystem::remove(libraryPath.string() + ".meta", error);
		}

		// Update navigation if a folder was deleted
		if (isFolder)
			m_currentPath = parentPath;

		// Clear selection
		m_selectedAsset.clear();

		BB_LOG("Asset deleted successfully =)");
	}
	
}