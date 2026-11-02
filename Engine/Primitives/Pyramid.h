#include "Primitives/Primitives.h"
#include "Shaders/Shader.h"

namespace BigBox
{

	class Pyramid : public Primitive
	{
	public:
		Pyramid();
		~Pyramid() override;

		void Draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& projection) override;

	private:
		void CreateMesh();

		Shader* m_shader = nullptr;
	};

} // namespace BigBox
