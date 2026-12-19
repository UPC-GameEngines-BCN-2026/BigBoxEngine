#include <SDL3/SDL_main.h>
#include <filesystem>
#include "Core/Application.h"
#include "Core/FileUtils.h"
#include "Editor/Editor.h"

int main(int argc, char* argv[]) {
    // Make relative paths ("Assets/...", "Library/...") resolve next to the exe,
    // no matter where the engine is launched from or which PC it runs on.
    std::error_code error;
    std::filesystem::current_path(BigBox::FileUtils::GetProjectRoot(), error);

    BigBox::Application app;
    BigBoxEditor::Editor editor;
    return app.Run(editor);
}
