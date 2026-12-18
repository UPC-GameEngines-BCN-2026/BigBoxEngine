#pragma once

#include <glm/glm.hpp>
#include <nlohmann/json_fwd.hpp>

namespace BigBox
{

    class Camera
    {
    public:
        Camera(float width, float height);

        glm::mat4 GetViewMatrix() const;
        glm::mat4 GetProjectionMatrix() const;

        void SetPosition(const glm::vec3& position);
	    void SetSize(float width, float height);
	    void Rotate(float deltaX, float deltaY);
	    void MoveForward(float distance);
	    void MoveSides(float distance);
	    void MoveVertical(float distance);
		void Zoom(float amount);
		void FocusAt(const glm::vec3& target);
		void Orbit(float deltaX, float deltaY);

		void Save(nlohmann::json& j) const;
		void Load(const nlohmann::json& j);


    private:
        glm::vec3 m_position;
        glm::vec3 m_target;
	    float m_yaw = -45.0f; // Horizontal angle in degrees
	    float m_pitch = -20.0f; // Vertical angle in degrees

        float m_width;
        float m_height;

        float m_fov;
        float m_nearPlane;
        float m_farPlane;
    };

} // namespace BigBox
