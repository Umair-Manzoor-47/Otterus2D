#pragma once
#include <Core/ECS/Registry.h>
#include <memory>
#include "IDisplay.h"

namespace otterus_editor {
	class SceneDisplay : public IDisplay
	{
	private:
		bool m_PlayScene, m_SceneLoaded;
		std::shared_ptr<SceneObject> m_ActivePlayScene;

	private:
		void LoadScene();
		void UnloadScene();
		void RenderScene() const;
	protected:
		void DrawToolbar() override;

	public:
		SceneDisplay();
		~SceneDisplay() = default;


		virtual void Draw() override;
		virtual void Update() override;
		virtual void OnSceneChanged(const std::shared_ptr<SceneObject>& newScene) override;


	};

}