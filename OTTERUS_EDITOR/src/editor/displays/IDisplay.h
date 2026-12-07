#pragma once
#include <vector>
#include <memory>

namespace otterus_editor {
	class SceneObject;

	class IDisplay
	{
	public:
		virtual ~IDisplay() = default;
		virtual void Draw() = 0;
		virtual void Update() {};
		virtual void OnSceneChanged(const std::shared_ptr<SceneObject>& newScene) {}

	protected:
		virtual void DrawToolbar() {}
	};

	struct DisplayHolder
	{
		std::vector<std::unique_ptr<IDisplay>> displays;
	};

}