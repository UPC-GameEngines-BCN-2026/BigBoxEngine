#include "Editor/EditorSettings.h"

#include <SDL3/SDL.h>

#include "Core/FileUtils.h"
#include "Core/FrameTimer.h"
#include "Core/JsonUtils.h"
#include "Core/Log.h"

namespace BigBoxEditor
{

	static const int MAX_FPS    = 240;
	static const int MIN_WIDTH  = 640;
	static const int MIN_HEIGHT = 480;

	bool EditorSettings::Load(const char* path)
	{
		if (BigBox::FileUtils::FileExists(path) == false)
			return false;

		nlohmann::json j;
		if (BigBox::JsonUtils::LoadJsonFile(path, j) == false)
		{
			BB_WARN("Could not read the settings '%s', using the default ones", path);
			return false;
		}

		maxFps = BigBox::JsonUtils::GetInt(j, "MaxFPS", maxFps);
		vsync = BigBox::JsonUtils::GetBool(j, "VSync", vsync);
		width = BigBox::JsonUtils::GetInt(j, "Width", width);
		height = BigBox::JsonUtils::GetInt(j, "Height", height);
		maximized = BigBox::JsonUtils::GetBool(j, "Maximized", maximized);
		resizable = BigBox::JsonUtils::GetBool(j, "Resizable", resizable);
		borderless = BigBox::JsonUtils::GetBool(j, "Borderless", borderless);
		fullscreen = BigBox::JsonUtils::GetString(j, "Fullscreen", fullscreen);

		if (maxFps < 0)
			maxFps = 0;
		if (maxFps > MAX_FPS)
			maxFps = MAX_FPS;
		if (width < MIN_WIDTH)
			width = MIN_WIDTH;
		if (height < MIN_HEIGHT)
			height = MIN_HEIGHT;

		BB_LOG("Settings loaded from '%s'", path);
		return true;
	}

	bool EditorSettings::Save(const char* path) const
	{
		nlohmann::json j;
		j["MaxFPS"] = maxFps;
		j["VSync"] = vsync;
		j["Width"] = width;
		j["Height"] = height;
		j["Maximized"] = maximized;
		j["Resizable"] = resizable;
		j["Borderless"] = borderless;
		j["Fullscreen"] = fullscreen;

		if (BigBox::FileUtils::SaveFile(path, BigBox::JsonUtils::ToText(j)) == false)
		{
			BB_ERROR("Could not save the settings '%s': %s", path, SDL_GetError());
			return false;
		}
		return true;
	}

	void EditorSettings::Apply(const BigBox::EngineContext& context) const
	{
		SDL_Window* window = context.window;
		const SDL_DisplayID display = SDL_GetDisplayForWindow(window);
		const SDL_DisplayMode* desktop = SDL_GetDesktopDisplayMode(display);

		context.timer->SetMaxFps(maxFps);
		SDL_GL_SetSwapInterval(vsync ? 1 : 0);

		int newWidth = width;
		int newHeight = height;
		if (desktop != nullptr && newWidth > desktop->w)
			newWidth = desktop->w;
		if (desktop != nullptr && newHeight > desktop->h)
			newHeight = desktop->h;

		SDL_SetWindowBordered(window, !borderless);
		SDL_SetWindowResizable(window, resizable);
		SDL_SetWindowSize(window, newWidth, newHeight);
		SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

		if (maximized == true)
			SDL_MaximizeWindow(window);

		if (fullscreen == "Desktop")
		{
			SDL_SetWindowFullscreenMode(window, nullptr);
			SDL_SetWindowFullscreen(window, true);
		}
		else if (fullscreen == "Exclusive")
		{
			SDL_DisplayMode mode;
			if (desktop != nullptr && SDL_GetClosestFullscreenDisplayMode(display, desktop->w, desktop->h, desktop->refresh_rate, false, &mode))
				SDL_SetWindowFullscreenMode(window, &mode);
			SDL_SetWindowFullscreen(window, true);
		}
	}

	void EditorSettings::ReadFrom(const BigBox::EngineContext& context)
	{
		SDL_Window* window = context.window;
		const SDL_WindowFlags flags = SDL_GetWindowFlags(window);

		maxFps = context.timer->GetMaxFps();

		int interval = 0;
		if (SDL_GL_GetSwapInterval(&interval) == true)
			vsync = interval != 0;

		if ((flags & SDL_WINDOW_FULLSCREEN) != 0)
		{
			if (SDL_GetWindowFullscreenMode(window) != nullptr)
				fullscreen = "Exclusive";
			else
				fullscreen = "Desktop";
			return;
		}

		fullscreen = "Windowed";
		resizable = (flags & SDL_WINDOW_RESIZABLE) != 0;
		borderless = (flags & SDL_WINDOW_BORDERLESS) != 0;

		if ((flags & SDL_WINDOW_MINIMIZED) != 0)
			return;

		maximized = (flags & SDL_WINDOW_MAXIMIZED) != 0;
		if (maximized == false)
			SDL_GetWindowSize(window, &width, &height);
	}

}
