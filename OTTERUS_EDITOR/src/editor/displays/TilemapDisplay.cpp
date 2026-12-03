#include "TilemapDisplay.h"
#include "Core/ECS/MainRegistry.h"
#include "Core/Resources/AssetManager.h"
#include "Rendering/Core/Camera2D.h"
#include "Rendering/Core/Renderer.h"
#include "Core/Systems/RenderSystem.h"
#include "Core/Systems/RenderUISystem.h"
#include "Core/Systems/RenderShapeSystem.h"

#include "editor/systems/GridSystem.h"
#include "editor/utilities/EditorFrameBuffer.h"
#include "editor/utilities/EditorTheme.h"

#include "Logger/Logger.h"
#include <imgui.h>

#include "Core/Scripting/InputManager.h"
#include "editor/commands/CommandManager.h"
#include "editor/scene/SceneManager.h"
#include "editor/scene/SceneObject.h"
#include "editor/utilities/EditorUtilities.h"
#include "editor/tools/gizmos/Gizmo.h"
#include "editor/tools/ToolManager.h"
#include "editor/tools/ToolAccessories.h"
#include "editor/tools/CreateTileTool.h"
#include "editor/utilities/ImGuiUtils.h"
#include "editor/utilities/Fonts/IconsFontAwesome5.h"

using namespace otterus_core::Systems;
namespace otterus_editor
{
void TilemapDisplay::RenderTilemap()
{
	auto currentScene = SCENE_MANAGER().GetCurrentScene();
	auto& mainRegistry = MAIN_REGISTRY();
	auto& editorFramebuffers = mainRegistry.GetContext<std::shared_ptr<EditorFramebuffers>>();
	auto& renderer = mainRegistry.GetContext<std::shared_ptr<otterus_rendering::Renderer>>();

	auto& renderSystem = mainRegistry.GetContext<std::shared_ptr<RenderSystem>>();
	auto& renderUISystem = mainRegistry.GetContext<std::shared_ptr<RenderUISystem>>();
	auto& renderShapeSystem = mainRegistry.GetContext<std::shared_ptr<RenderShapeSystem>>();

	auto activeGizmo = TOOL_MANAGER().GetActiveGizmo();
	const auto& fb = editorFramebuffers->mapFramebuffers[ FramebufferType::TILEMAP ];

	fb->CheckResize();
	fb->Bind();
	renderer->SetViewport( 0, 0, fb->GetWidth(), fb->GetHeight() );
	const auto& clearColor = THEME_TOKENS().tilemapViewportClear;
	renderer->SetClearColor( clearColor.x, clearColor.y, clearColor.z, clearColor.w );
	renderer->ClearBuffers( true, true, false );
	if (!currentScene)
	{
		fb->Unbind();
		return;
	}

	auto& gridSystem = mainRegistry.GetContext<std::shared_ptr<GridSystem>>();
	gridSystem->Update( *currentScene, *m_pTilemapCam );

	renderSystem->Update(currentScene->GetRegistry(), *m_pTilemapCam, currentScene->GetLayerParams());
	renderShapeSystem->Update(currentScene->GetRegistry(), *m_pTilemapCam);
	renderUISystem->Update( currentScene->GetRegistry());

	auto activeTool = TOOL_MANAGER().GetActiveTool();
	if (activeTool)
	{
		activeTool->Draw();
	}

	if (activeGizmo) {
		activeGizmo->Draw();
	}

	fb->Unbind();

}

void TilemapDisplay::LoadNewScene()
{
	auto currentScene = SCENE_MANAGER().GetCurrentScene();
	if (!currentScene)
		return;

	auto& toolManager = TOOL_MANAGER();
	if (!toolManager.SetupTools(currentScene->GetRegistryPtr(), m_pTilemapCam.get()))
	{
		OTTERUS_ASSERT(false && "Tool setup failed.");
		__debugbreak();
	}

	if (!SCENE_MANAGER().GetCurrentTileset().empty())
	{
		toolManager.SetToolsCurrentTileset(SCENE_MANAGER().GetCurrentTileset());
	}
}

void TilemapDisplay::PanZoomCamera(const glm::vec2 &mousePos) {
	if (!m_pTilemapCam)
		return;

	auto& mouse = INPUT_MANAGER().GetMouse();

	if ( !mouse.IsBtnJustPressed(OT_MOUSE_MIDDLE) && !mouse.IsBtnPressed(OT_MOUSE_MIDDLE)
		&& mouse.GetMouseWheelY() == 0 )
		return;

	static glm::vec2 startPos{0.f};
	auto screenOffset = m_pTilemapCam->GetScreenOffset();
	bool offsetChanged{ false }, scaleChanged{ false };

	if (mouse.IsBtnJustPressed(OT_MOUSE_MIDDLE)) {
		startPos = mousePos;
	}

	if (mouse.IsBtnPressed(OT_MOUSE_MIDDLE)) {
		screenOffset += (mousePos - startPos);
		offsetChanged = true;
	}

	glm::vec2 currentWorldPos = m_pTilemapCam->ScreenCoordToWorld( mousePos );
	float scale = m_pTilemapCam->GetScale();

	if (mouse.GetMouseWheelY() == 1) {

		scale += 0.2f;
		scaleChanged = true;
		offsetChanged = true;

	} else if (mouse.GetMouseWheelY() == -1) {

		scale -= 0.2f;
		scaleChanged = true;
		offsetChanged = true;
	}

	scale = std::clamp(scale, 1.f, 10.f);

	if (scaleChanged) {
		m_pTilemapCam->SetScale(scale);
	}

	glm::vec2 afterMovePos = m_pTilemapCam->ScreenCoordToWorld(mousePos);
	screenOffset += (afterMovePos - currentWorldPos);

	if (offsetChanged) {
		m_pTilemapCam->SetScreenOffset( screenOffset );
	}
	startPos = mousePos;
}

void TilemapDisplay::DrawToolbar() {
	const auto& metrics = THEME_METRICS();
	const ImVec2 btnSize = metrics.toolbarButtonSize;

	ImGui::Separator();
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{ metrics.toolbarItemGap, 0.f });

	auto& commandManager = COMMAND_MANAGER();
	if (commandManager.UndoEmpty())
	{
		ui::DisabledButton(ICON_FA_UNDO, btnSize, "Undo [CTRL + Z] - Nothing to undo.");
	}
	else
	{
		if (ImGui::Button(ICON_FA_UNDO, btnSize))
			commandManager.Undo();
		ui::ItemTooltip("Undo [CTRL + Z]");
	}

	ImGui::SameLine();

	if (commandManager.RedoEmpty())
	{
		ui::DisabledButton(ICON_FA_REDO, btnSize, "Redo [CTRL + SHIFT + Z] - Nothing to redo.");
	}
	else
	{
		if (ImGui::Button(ICON_FA_REDO, btnSize))
			commandManager.Redo();
		ui::ItemTooltip("Redo [CTRL + SHIFT + Z]");
	}

	ImGui::SameLine(0.f, metrics.toolbarGroupGap);

	auto& toolManager = TOOL_MANAGER();
	const ToolType activeToolType = toolManager.GetActiveToolType();
	const GizmoType activeGizmoType = toolManager.GetActiveGizmoType();

	if (ui::SelectableButton(ICON_FA_ARROWS_ALT, activeGizmoType == GizmoType::TRANSLATE, btnSize,
			"Translate [W] - Translate/Move game objects"))
	{
		toolManager.SetActiveGizmo(GizmoType::TRANSLATE);
	}

	ImGui::SameLine();

	if (ui::SelectableButton(ICON_FA_EXPAND, activeGizmoType == GizmoType::SCALE, btnSize,
			"Scale [E] - Scale game objects"))
	{
		toolManager.SetActiveGizmo(GizmoType::SCALE);
	}

	ImGui::SameLine();

	if (ui::SelectableButton(ICON_FA_CIRCLE_NOTCH, activeGizmoType == GizmoType::ROTATE, btnSize,
			"Rotate [R] - Rotates game object."))
	{
		toolManager.SetActiveGizmo(GizmoType::ROTATE);
	}

	ImGui::SameLine(0.f, metrics.toolbarGroupGap);

	if (ui::SelectableButton(ICON_FA_STAMP, activeToolType == ToolType::CREATE_TILE, btnSize,
			"Create Tile [T] - Creates a single tile."))
	{
		toolManager.SetToolActive(ToolType::CREATE_TILE);
	}

	ImGui::SameLine();

	if (ui::SelectableButton(ICON_FA_CHESS_BOARD, activeToolType == ToolType::RECT_FILL_TILE, btnSize,
			"Rect Tile Tool [Y] - Creates tiles inside of created rectangle."))
	{
		toolManager.SetToolActive(ToolType::RECT_FILL_TILE);
	}

	ImGui::PopStyleVar();
	ImGui::Separator();
	ImGui::Spacing();
}

TilemapDisplay::TilemapDisplay()
	: m_pTilemapCam{ std::make_unique<otterus_rendering::Camera2D>() }
{}

void TilemapDisplay::Draw()
{
	if ( !ImGui::Begin( "Tilemap Editor" ) )
	{
		ImGui::End();
		return;
	}

	DrawToolbar();
	RenderTilemap();

	auto& mainRegistry = MAIN_REGISTRY();

	if ( ImGui::BeginChild( "##tilemap", ImVec2{ 0, 0 }, false, ImGuiWindowFlags_NoScrollWithMouse ) )
	{
		auto& editorFramebuffers = mainRegistry.GetContext<std::shared_ptr<EditorFramebuffers>>();
		const auto& fb = editorFramebuffers->mapFramebuffers[ FramebufferType::TILEMAP ];

		ImVec2 imageSize{ static_cast<float>( fb->GetWidth() ), static_cast<float>( fb->GetHeight() ) };
		ImVec2 windowSize{ ImGui::GetWindowSize() };

		float x = ( windowSize.x - imageSize.x ) * 0.5f;
		float y = ( windowSize.y - imageSize.y ) * 0.5f;

		ImGui::SetCursorPos( ImVec2{ x, y } );
		ImGuiIO io = ImGui::GetIO();
		auto relativePos = ImGui::GetCursorScreenPos();
		auto windowPos = ImGui::GetWindowPos();

		if (auto activeTool = TOOL_MANAGER().GetActiveToolFromAbstract())
		{
			activeTool->SetRelativeCoords( glm::vec2{ relativePos.x, relativePos.y } );
			activeTool->SetCursorCoords( glm::vec2{ io.MousePos.x, io.MousePos.y } );
			activeTool->SetWindowPos( glm::vec2{ windowPos.x, windowPos.y } );
			activeTool->SetWindowSize( glm::vec2{ windowSize.x, windowSize.y } );

			activeTool->SetOverTilemapWindow(ImGui::IsWindowHovered());
		}
		ImGui::Image( (ImTextureID)fb->GetTextureID(), imageSize, ImVec2{ 0.f, 1.f }, ImVec2{ 1.f, 0.f } );

		// Accept incoming Scene Drop
		if (ImGui::BeginDragDropTarget())
		{
			const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(DROP_SCENE_SRC);
			if (payload)
			{
				SCENE_MANAGER().SetCurrentScene( std::string{ (const char*)payload->Data } );
				LoadNewScene();
				m_pTilemapCam->Reset();
			}
			ImGui::EndDragDropTarget();
		}

		if ( fb->GetWidth() != static_cast<int>( windowSize.x ) || fb->GetHeight() != static_cast<int>( windowSize.y ) )
		{
			fb->Resize( static_cast<int>( windowSize.x ), static_cast<int>( windowSize.y ) );
			m_pTilemapCam->Resize(static_cast<int>( windowSize.x ), static_cast<int>( windowSize.y ));
		}
	}
	ImGui::EndChild();
	ImGui::End();
}

void TilemapDisplay::Update()
{
	auto currentScene = SCENE_MANAGER().GetCurrentScene();
	if (!currentScene)
		return;

	auto activeTool = TOOL_MANAGER().GetActiveTool();
	if (activeTool && activeTool->IsOverTilemapWindow() && !ImGui::GetDragDropPayload())
	{
		PanZoomCamera(activeTool->GetMouseScreenCoords());

		activeTool->Update(currentScene->GetCanvas());
		activeTool->Create();
	}


	auto activeGizmo = TOOL_MANAGER().GetActiveGizmo();
	if (activeGizmo && activeGizmo->IsOverTilemapWindow() && !ImGui::GetDragDropPayload())
	{
		PanZoomCamera(activeGizmo->GetMouseScreenCoords());
		activeGizmo->Update(currentScene->GetCanvas());
	}
	m_pTilemapCam->Update();

	auto& keyboard = INPUT_MANAGER().GetKeyboard();
	if (keyboard.IsKeyPressed(OT_KEY_LCTRL) && keyboard.IsKeyJustPressed(OT_KEY_Z)) {
		if (keyboard.IsKeyPressed(OT_KEY_LSHIFT))
			COMMAND_MANAGER().Redo();
		else
			COMMAND_MANAGER().Undo();
	}
}

}
