#include "Editor/Windows/ScreenWindow.h"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <sdl3/SDL.h>
#include <imgui.h>


ScreenWindow::ScreenWindow()
	:EditorWindow("Screen")
{
	m_camera = new Camera(800, 600); //PEPE fer resize en comptes de hardcodejat
	m_cube = new Cube();
	m_sphere = new Sphere();
	m_pyramid = new Pyramid();
	m_cylinder = new Cylinder();
	
	m_cube->SetPosition(
		glm::vec3(0.0f, 0.0f, 0.0f));

	m_sphere->SetPosition(
		glm::vec3(2.5f, 0.0f, 0.0f));

	m_cylinder->SetPosition(
		glm::vec3(-2.5f, 0.0f, 0.0f));
	m_pyramid->SetPosition(
		glm::vec3(0.0f, 0.0f, -2.5f));
}

ScreenWindow::~ScreenWindow()
{
	delete m_cube;
	m_cube = nullptr;
	
	delete m_sphere;
	m_sphere = nullptr;

	delete m_camera;
	m_camera = nullptr;

	delete m_cylinder;
	m_cylinder = nullptr;

	delete m_pyramid;
	m_pyramid = nullptr;

	DestroyFramebuffer();
}

void ScreenWindow::CreateFramebuffer(int width, int height)
{
	glGenFramebuffers(1, &m_framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);

	glGenTextures(1, &m_colorTexture);
	glBindTexture(GL_TEXTURE_2D, m_colorTexture);

	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		GL_RGBA8,
		width,
		height,
		0,
		GL_RGBA,
		GL_UNSIGNED_BYTE,
		nullptr
	);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glFramebufferTexture2D(
		GL_FRAMEBUFFER,
		GL_COLOR_ATTACHMENT0,
		GL_TEXTURE_2D,
		m_colorTexture,
		0
	);

	//Depth + buffer
	glGenRenderbuffers(1, &m_depthBuffer);
	glBindRenderbuffer(GL_RENDERBUFFER, m_depthBuffer);

	glRenderbufferStorage(
		GL_RENDERBUFFER,
		GL_DEPTH24_STENCIL8,
		width,
		height
	);

	glFramebufferRenderbuffer(
		GL_FRAMEBUFFER,
		GL_DEPTH_STENCIL_ATTACHMENT,
		GL_RENDERBUFFER,
		m_depthBuffer
	);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		SDL_Log("Screen frambuffer is not complete");
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	m_width = width;
	m_height = height;
}

void ScreenWindow::DestroyFramebuffer()
{
	if (m_depthBuffer != 0)
	{
		glDeleteRenderbuffers(1, &m_depthBuffer);
		m_depthBuffer = 0;
	}

	if (m_colorTexture != 0)
	{
		glDeleteTextures(1, &m_colorTexture);
		m_colorTexture = 0;
	}

	if (m_framebuffer != 0)
	{
		glDeleteFramebuffers(1, &m_framebuffer);
		m_framebuffer = 0;
	}

	m_width = 0;
	m_height = 0;
}

void ScreenWindow::ResizeFramebuffer(int width, int height)
{
	if (width <= 0 || height <= 0) return;

	if (width == m_width || height == m_height) return;

	DestroyFramebuffer();
	CreateFramebuffer(width, height);
}

void ScreenWindow::DrawContent()
{
	ImVec2 availableSize = ImGui::GetContentRegionAvail(); // PEPE aquí deu ser es problema de sa deformació a nes docking de nes viewport

	if (availableSize.x > 0.0f && availableSize.y > 0.0f)
	{
		m_camera->SetSize(
			availableSize.x,
			availableSize.y
		);
	}

	int width = static_cast<int>(availableSize.x);
	int height = static_cast<int>(availableSize.y);

	if (width <= 0 || height <= 0) return;

	ResizeFramebuffer(width, height);

	//Render our 3D scene into te framebuffer
	glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);

	glViewport(0, 0, width, height);

	glEnable(GL_DEPTH_TEST);

	glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//3D scene rendering
	glm::mat4 view = m_camera->GetViewMatrix();
	glm::mat4 projection = m_camera->GetProjectionMatrix();

	m_cube->Draw(view, projection);
	m_sphere->Draw(view, projection);
	m_pyramid->Draw(view, projection);
	m_cylinder->Draw(view, projection);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	//Show framebuffer texture inside ImGui window
	ImGui::Image(
		(ImTextureID)(intptr_t)m_colorTexture,
		availableSize,
		ImVec2(0, 1),
		ImVec2(1, 0)
	);
}

void ScreenWindow::ProcessEvent(const SDL_Event& event)
{
	// Handle mouse button down event to start camera control when clicking inside the window
	if(event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
	   event.button.button == SDL_BUTTON_RIGHT)
	{
		if (ImGui::IsWindowHovered())
		{
			m_cameraControll = true;
			m_firstMouse = true; // Reset first mouse to avoid jump
		}
	}

	if (event.type == SDL_EVENT_MOUSE_BUTTON_UP &&
		event.button.button == SDL_BUTTON_RIGHT)
	{
		m_cameraControll = false;
	}


	if(m_cameraControll && event.type == SDL_EVENT_MOUSE_MOTION)
	{
		float mouseX = event.motion.x;
		float mouseY = event.motion.y;

		//Save the last mouse position to calculate the offset for camera rotation 
		if (m_firstMouse)
		{
			m_lasMouseX = mouseX;
			m_lasMouseY = mouseY;
			m_firstMouse = false;
		}

		// Calculate the offset of the mouse movement
		float deltaX = mouseX - m_lasMouseX;
		float deltaY = m_lasMouseY - mouseY; 

		m_lasMouseX = mouseX;
		m_lasMouseY = mouseY;

		// Rotate the camera based on the mouse movement
		m_camera->Rotate(deltaX, deltaY);
		SDL_Log("Mouse delta : % .2f, % .2f", deltaX, deltaY);
	}
}