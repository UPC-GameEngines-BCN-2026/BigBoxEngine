#include "Core/Simulation.h"

#include "Core/Log.h"
#include "Render/Mesh.h"
#include "Resources/Library.h"
#include "Scene/GameObject.h"
#include "Scene/Scene.h"

namespace BigBox
{

	Simulation::Simulation(Scene& scene) : m_scene(scene)
	{
	}

	void Simulation::Start()
	{
		if (m_state == SimulationState::Playing)
			return;

		if (m_state == SimulationState::Stopped)
		{
			SaveState();
			m_time = 0.0f;
			BB_LOG("Simulation started");
		}
		else
		{
			BB_LOG("Simulation resumed at %.2f s", m_time);
		}

		m_state = SimulationState::Playing;
	}

	void Simulation::Pause()
	{
		if (m_state != SimulationState::Playing)
			return;

		m_state = SimulationState::Paused;
		m_deltaTime = 0.0f;
		BB_LOG("Simulation paused at %.2f s", m_time);
	}

	void Simulation::Stop()
	{
		if (m_state == SimulationState::Stopped)
			return;

		RestoreState();
		m_state = SimulationState::Stopped;
		m_time = 0.0f;
		m_deltaTime = 0.0f;
		BB_LOG("Simulation stopped, the scene is back to its original state");
	}

	void Simulation::Update(float deltaTime)
	{
		if (m_state == SimulationState::Playing)
		{
			m_deltaTime = deltaTime;
			m_time = m_time + deltaTime;
		}
		else
		{
			m_deltaTime = 0.0f;
		}
	}

	void Simulation::SaveState()
	{
		m_savedScene = nlohmann::json();
		m_savedMeshes.clear();
		m_savedTextures.clear();

		m_scene.Save(m_savedScene);

		for (int i = 0; i < m_scene.GetGameObjects().size(); i++)
		{
			const GameObject& gameObject = *m_scene.GetGameObjects()[i];

			if (gameObject.GetMeshComponent().mesh != nullptr)
			{
				SavedMesh saved;
				saved.path = gameObject.GetMeshComponent().path;
				saved.mesh = gameObject.GetMeshComponent().mesh;
				m_savedMeshes.push_back(saved);
			}

			if (gameObject.GetMaterial().albedo != nullptr)
			{
				SavedTexture saved;
				saved.texture = gameObject.GetMaterial().albedo;
				saved.minFilter = saved.texture->GetMinFilter();
				saved.magFilter = saved.texture->GetMagFilter();
				m_savedTextures.push_back(saved);
			}
		}
	}

	void Simulation::RestoreState()
	{
		for (int i = 0; i < m_savedMeshes.size(); i++)
			Library::KeepMesh(m_savedMeshes[i].path, m_savedMeshes[i].mesh);

		for (int i = 0; i < m_savedTextures.size(); i++)
		{
			m_savedTextures[i].texture->SetMinFilter(m_savedTextures[i].minFilter);
			m_savedTextures[i].texture->SetMagFilter(m_savedTextures[i].magFilter);
			Library::KeepTexture(m_savedTextures[i].texture);
		}

		m_scene.Load(m_savedScene);

		m_savedScene = nlohmann::json();
		m_savedMeshes.clear();
		m_savedTextures.clear();
	}

}
