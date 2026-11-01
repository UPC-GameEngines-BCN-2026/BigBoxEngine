#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "Core/Application.h"
#include "Editor/Editor.h"
#include "Core/Log.h"



static const char* WINDOW_TITLE  = "BigBoxEngine"; //temporary values, overwritten by engine.json
static const int   WINDOW_WIDTH  = 1280;
static const int   WINDOW_HEIGHT = 720;

int main(int argc, char* argv[])
{
    void BigBox::Log::CaptureSDLLogs();

    // The engine owns the window, the GL context and the engine-wide systems. The editor only gets pointers to them.
    BigBox::Application app;
    if (!app.Init(WINDOW_TITLE, WINDOW_WIDTH, WINDOW_HEIGHT))
        return -1;

    BigBoxEditor::Editor editor;
    if (!editor.Init(app.GetContext(), BigBox::Application::GLSL_VERSION))
    {
        SDL_Log("Error initialising the editor");
        app.Shutdown();
        return -1;
    }

    while (app.IsRunning())
    {
        SDL_Event event;
        while (app.PollEvent(event))
            editor.ProcessEvent(event);

        if (!app.IsMinimized())
        {
            editor.Update();
            if (editor.WantsToQuit())
                app.Quit();

            app.BeginFrame();
            editor.Render();
            app.Present();
        }
        else
        {
            SDL_Delay(10);
        }

        app.EndFrame();
    }

    editor.Shutdown();
    app.Shutdown();

    return 0;
}
