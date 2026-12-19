#pragma once

#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Render/Texture.h"

namespace BigBox
{

	class Mesh;
	class Scene;

	enum class SimulationState { Stopped, Playing, Paused };

	class Simulation
	{
	public:
		explicit Simulation(Scene& scene);

		void Start();
		void Pause();
		void Stop();
		void Update(float deltaTime);

		SimulationState GetState() const { return m_state; }
		bool IsStopped() const { return m_state == SimulationState::Stopped; }
		float GetTime() const { return m_time; }
		float GetDeltaTime() const { return m_deltaTime; }

	private:
		struct SavedMesh
		{
			std::string path;
			std::shared_ptr<Mesh> mesh;
		};

		struct SavedTexture
		{
			std::shared_ptr<Texture> texture;
			TextureFilter minFilter;
			TextureFilter magFilter;
		};

		void SaveState();
		void RestoreState();

		Scene& m_scene;
		SimulationState m_state = SimulationState::Stopped;
		float m_time = 0.0f;
		float m_deltaTime = 0.0f;

		nlohmann::json m_savedScene;
		std::vector<SavedMesh> m_savedMeshes;
		std::vector<SavedTexture> m_savedTextures;
	};

}
