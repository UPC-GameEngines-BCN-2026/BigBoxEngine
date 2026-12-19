#pragma once

#include <string>

#include "Core/EngineContext.h"

namespace BigBoxEditor
{

	struct EditorSettings
	{
		int maxFps = 0;
		bool vsync = true;
		int width = 1280;
		int height = 720;
		bool maximized = false;
		bool resizable = true;
		bool borderless = false;
		std::string fullscreen = "Windowed";

		bool Load(const char* path);
		bool Save(const char* path) const;

		void Apply(const BigBox::EngineContext& context) const;
		void ReadFrom(const BigBox::EngineContext& context);
	};

}
