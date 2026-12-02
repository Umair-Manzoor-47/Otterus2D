#include "Gizmo.h"
#include "Core/ECS/MainRegistry.h"
#include "Core/Resources/AssetManager.h"
#include "Core/ECS/Entity.h"
#include "Core/ECS/Components/AllComponents.h"
#include "Core/CoreUtilities/CoreUtilities.h"

#include "editor/utilities/EditorUtilities.h"

#include "Logger/Logger.h"

#include "Rendering/Core/BatchRenderer.h"
#include "Rendering/Essentials/Vertex.h"

using namespace otterus_core::ECS;

namespace otterus_editor
{
    Gizmo::Gizmo()
    : Gizmo( GizmoAxisParams{ .transform = TransformComponent{ .scale = glm::vec2{ 1.f, 0.5f } },
                                  .axisColor = XAXIS_GIZMO_COLOR,
                                  .axisHoveredColor = XAXIS_HOVERED_GIZMO_COLOR,
                                  .axisDisabledColor = GRAYED_OUT_GIZMO_COLOR },
                 GizmoAxisParams{ .transform = TransformComponent{ .scale = glm::vec2{ 0.5f, 1.f } },
                                  .axisOffset = glm::vec2{ -4.f },
                                  .axisColor = YAXIS_GIZMO_COLOR,
                                  .axisHoveredColor = YAXIS_HOVERED_GIZMO_COLOR,
                                  .axisDisabledColor = GRAYED_OUT_GIZMO_COLOR },
                 false )
    {
    }

    Gizmo::Gizmo(const GizmoAxisParams& xAxisParams, const GizmoAxisParams& yAxisParams, bool isOneAxis)
        : AbstractTool()
        , m_XAxisParams{ nullptr }
        , m_YAxisParams{ nullptr }
        , m_BatchRenderer{ std::make_unique<otterus_rendering::SpriteBatchRenderer>() }
        , m_SelectedEntity{ entt::null }
        , m_LastMousePos{ 0.f }
        , m_OverXAxis{ false }
        , m_OverYAxis{ false }
        , m_HoldingX{ false }
        , m_HoldingY{ false }
        , m_Hidden{ false }
        , m_OnlyOneAxis{ isOneAxis }
    {
        m_XAxisParams = std::make_unique<GizmoAxisParams>( xAxisParams );

        if ( m_OnlyOneAxis )
            return;

        m_YAxisParams = std::make_unique<GizmoAxisParams>( yAxisParams );
    }

    void Gizmo::Update(Canvas& canvas)
    {
        m_LastMousePos = GetMouseScreenCoords();
        AbstractTool::Update( canvas );
    }

    void Gizmo::Draw()
    {
    }

    void Gizmo::SetSelectedEntity(entt::entity entity)
    {
        m_SelectedEntity = entity;

        if ( m_SelectedEntity != entt::null && m_Registry )
        {
            Entity ent{ *m_Registry, entity };
            SetGizmoPosition( ent );
        }
    }

    void Gizmo::Hide()
    {
        if ( m_XAxisParams )
            m_XAxisParams->sprite.isHidden = true;

        if ( m_YAxisParams )
            m_YAxisParams->sprite.isHidden = true;

        m_Hidden = true;
    }

    void Gizmo::Show()
    {
        if ( m_Hidden && m_SelectedEntity != entt::null )
        {
            if ( m_XAxisParams )
                m_XAxisParams->sprite.isHidden = false;

            if ( m_YAxisParams )
                m_YAxisParams->sprite.isHidden = false;

            m_Hidden = false;
        }

    }

    void Gizmo::Init(const std::string& xAxisTextureName, const std::string& yAxisTextureName)
    {
        m_XAxisParams->sprite.texture_name = xAxisTextureName;
        auto XAxisTexture = MAIN_REGISTRY().GetAssetManager().GetTexture( xAxisTextureName );
        OTTERUS_ASSERT( XAxisTexture && "Texture must exist!" );
        m_XAxisParams->sprite.width = XAxisTexture->GetWidth();
        m_XAxisParams->sprite.height = XAxisTexture->GetHeight();
        m_XAxisParams->sprite.color = m_XAxisParams->axisColor;

        otterus_core::GenerateUVs( m_XAxisParams->sprite, XAxisTexture->GetWidth(), XAxisTexture->GetHeight() );

        if ( !m_OnlyOneAxis )
        {
            // Setup y-axis
            m_YAxisParams->sprite.texture_name = yAxisTextureName;
            auto yAxisTexture = MAIN_REGISTRY().GetAssetManager().GetTexture( yAxisTextureName );
            OTTERUS_ASSERT( yAxisTexture && "Texture must exist!" );
            m_YAxisParams->sprite.width = yAxisTexture->GetWidth();
            m_YAxisParams->sprite.height = yAxisTexture->GetHeight();
            m_YAxisParams->sprite.color = m_YAxisParams->axisColor;

            otterus_core::GenerateUVs( m_YAxisParams->sprite, yAxisTexture->GetWidth(), yAxisTexture->GetHeight() );
        }

        Hide();
    }

    void Gizmo::ExamineMousePosition()
    {
    }

    float Gizmo::GetDeltaX()
    {
        if ( !IsOverTilemapWindow() || OutOfBounds() )
            return 0.f;

        if ( !m_OverXAxis && !m_HoldingX )
            return 0.f;

        if ( MouseBtnPressed( EMouseButton::LEFT ) && MouseMoving() )
        {
            m_HoldingX = true;
            return std::ceil( ( GetMouseScreenCoords().x - m_LastMousePos.x ) / m_Camera->GetScale() );
        }

        if ( MouseBtnJustReleased( EMouseButton::LEFT ) )
        {
            m_HoldingX = false;
        }

        return 0.f;
    }

    float Gizmo::GetDeltaY()
    {
        if ( !IsOverTilemapWindow() || OutOfBounds() || m_OnlyOneAxis )
            return 0.f;

        if ( !m_OverYAxis && !m_HoldingY )
            return 0.f;

        if ( MouseBtnPressed( EMouseButton::LEFT ) && MouseMoving() )
        {
            m_HoldingY = true;
            return std::ceil( ( GetMouseScreenCoords().y - m_LastMousePos.y ) / m_Camera->GetScale() );
        }

        if ( MouseBtnJustReleased( EMouseButton::LEFT ) )
        {
            m_HoldingY = false;
        }

        return 0.f;
    }

    void Gizmo::SetGizmoPosition(Entity& entity)
    {
    }
}
