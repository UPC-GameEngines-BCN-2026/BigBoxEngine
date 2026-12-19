#include "Editor/Windows/ResourcesWindow.h"

#include <imgui.h>
#include <vector>

//engine includes
#include "Resources/Library.h"

namespace BigBoxEditor {

    static void DrawResourceTable(const char* id, const std::vector<BigBox::LoadedResource>& resources) {
        if (resources.empty()) {
            ImGui::TextDisabled("None loaded");
            return;
        }

        ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable;
        if (!ImGui::BeginTable(id, 3, flags))
            return;

        ImGui::TableSetupColumn("Name");
        ImGui::TableSetupColumn("References", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn("Path");
        ImGui::TableHeadersRow();

        for (int i = 0; i < resources.size(); i++) {
            const BigBox::LoadedResource& resource = resources[i];
            ImGui::TableNextRow();

            ImGui::TableNextColumn();
            ImGui::TextUnformatted(resource.name.c_str());

            ImGui::TableNextColumn();
            ImGui::Text("%ld", resource.references);

            ImGui::TableNextColumn();
            ImGui::TextUnformatted(resource.path.c_str());
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", resource.path.c_str());
        }

        ImGui::EndTable();
    }

    void ResourcesWindow::DrawContent() {
        std::vector<BigBox::LoadedResource> meshes = BigBox::Library::GetLoadedMeshes();
        std::vector<BigBox::LoadedResource> textures = BigBox::Library::GetLoadedTextures();

        if (ImGui::CollapsingHeader("Meshes", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("Loaded: %d", (int)meshes.size());
            DrawResourceTable("meshes", meshes);
        }

        if (ImGui::CollapsingHeader("Textures", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("Loaded: %d", (int)textures.size());
            DrawResourceTable("textures", textures);
        }
    }

} // namespace BigBoxEditor