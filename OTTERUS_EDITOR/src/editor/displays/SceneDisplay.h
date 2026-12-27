#pragma once

#include <Core/Runtime/SceneRuntime.h>
#include <memory>
#include "IDisplay.h"

namespace otterus_editor {
	class SceneDisplay : public IDisplay
	{
	private:
		otterus_core::SceneRuntime m_SceneRuntime{};
		std::shared_ptr<SceneObject> m_ActivePlayScene{ nullptr };

	private:
		void LoadScene();
		void UnloadScene();
		void RenderScene() const;

	protected:
		void DrawToolbar() override;

	public:
		SceneDisplay() = default;
		~SceneDisplay() = default;

		virtual void Draw() override;
		virtual void Update() override;
		virtual void OnSceneChanged(const std::shared_ptr<SceneObject>& newScene) override;
	};
}
