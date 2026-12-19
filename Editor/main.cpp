#include <SDL3/SDL_main.h>
#include "Core/Application.h"
#include "Editor/Editor.h"

int main(int argc, char* argv[]) {
    BigBox::Application app;
    BigBoxEditor::Editor editor;
    return app.Run(editor);
}