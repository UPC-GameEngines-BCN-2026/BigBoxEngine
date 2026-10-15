#pragma once

#include <string>
#include <utility>

#include <imgui.h>

#include "Editor/EditorWindow.h"
#include "Primitives/Cube.h"
#include "Primitives/Sphere.h"
#include "Primitives/Pyramid.h"
#include "Primitives/Cylinder.h"
#include "Camera/Camera.h"

class ScreenWindow : public EditorWindow
{
public:
	ScreenWindow();
	~ScreenWindow() override;	

protected:
	void DrawContent() override;

private:
	void CreateFramebuffer(int width, int height);
	void DestroyFramebuffer();
	void ResizeFramebuffer(int width, int height);

private:
	unsigned int m_framebuffer = 0;
	unsigned int m_colorTexture = 0;
	unsigned int m_depthBuffer = 0;

	int m_width = 0;
	int m_height = 0;

	Camera* m_camera = nullptr;
	Cube* m_cube = nullptr;
	Sphere* m_sphere = nullptr;
	Cylinder* m_cylinder = nullptr;
	Pyramid* m_pyramid = nullptr;
};
