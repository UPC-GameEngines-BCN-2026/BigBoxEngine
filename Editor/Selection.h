#pragma once

namespace BigBox { class GameObject; }

namespace BigBoxEditor {

	struct Selection {
		BigBox::GameObject* gameObject = nullptr; //raw pointer because the selection does not own the object, it belongs to Scene
	};

} // namespace BigBoxEditor