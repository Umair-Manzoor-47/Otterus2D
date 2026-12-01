#pragma once
#include <Core/ECS/Registry.h>
#include "IDisplay.h"

namespace otterus_editor {
	class SceneDisplay : public IDisplay
	{
	private:
		bool m_PlayScene, m_SceneLoaded;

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


	};

}