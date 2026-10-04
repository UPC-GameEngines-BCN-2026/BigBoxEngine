#include <glad/glad.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "Core/EngineContext.h"
#include "Core/FrameTimer.h"
#include "Core/RenderSettings.h"
#include "Editor/Editor.h"

static const char* WINDOW_TITLE  = "BigBoxEngine"; //temporary values, overwritten by engine.json
static const int   WINDOW_WIDTH  = 1280;
static const int   WINDOW_HEIGHT = 720;
static const char* GLSL_VERSION  = "#version 460";

int main(int argc, char* argv[])
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("SDL_Init error: %s", SDL_GetError());
        return -1;
    }
    SDL_Log("SDL initialised");

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_Window* window = SDL_CreateWindow(WINDOW_TITLE, WINDOW_WIDTH, WINDOW_HEIGHT,
                                          SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (window == nullptr)
    {
        SDL_Log("Error creating the window: %s", SDL_GetError());
        SDL_Quit();
        return -1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (glContext == nullptr)
    {
        SDL_Log("Error creating the OpenGL context: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }
    SDL_GL_MakeCurrent(window, glContext);
    SDL_GL_SetSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
    {
        SDL_Log("Error initialising GLAD");
        SDL_GL_DestroyContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }
    SDL_Log("OpenGL %s (%s)", (const char*)glGetString(GL_VERSION),
                              (const char*)glGetString(GL_RENDERER));

    int pixelW = 0, pixelH = 0;
    SDL_GetWindowSizeInPixels(window, &pixelW, &pixelH);
    glViewport(0, 0, pixelW, pixelH);

    // Engine-wide systems. They live here and the editor only gets pointers to them.
    FrameTimer     timer;
    RenderSettings renderSettings;
    timer.Init();

    EngineContext context;
    context.window    = window;
    context.glContext = glContext;
    context.timer     = &timer;
    context.render    = &renderSettings;

    Editor editor;
    if (!editor.Init(context, GLSL_VERSION))
    {
        SDL_Log("Error initialising the editor");
        SDL_GL_DestroyContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    bool running = true;
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            editor.ProcessEvent(event);

            switch (event.type)
            {
            case SDL_EVENT_QUIT:
                running = false;
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                if (event.window.windowID == SDL_GetWindowID(window))
                    running = false;
                break;
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                glViewport(0, 0, event.window.data1, event.window.data2);
                break;
            default:
                break;
            }
        }

        const bool minimized = (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
        if (!minimized)
        {
            editor.Update();
            if (editor.WantsToQuit())
                running = false;

            const float b = renderSettings.brightness;
            glClearColor(renderSettings.clearColor[0] * b,
                         renderSettings.clearColor[1] * b,
                         renderSettings.clearColor[2] * b, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            editor.Render();
            SDL_GL_SwapWindow(window);
        }
        else
        {
            SDL_Delay(10); 
        }

        timer.EndFrame();
    }

    editor.Shutdown();
    SDL_GL_DestroyContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
