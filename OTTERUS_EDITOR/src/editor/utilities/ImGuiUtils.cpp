#include "ImGuiUtils.h"
#include "editor/utilities/EditorTheme.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>

namespace otterus_editor::ui
{
    namespace
    {
        constexpr float kToggleHeightRatio = 0.72f;
        constexpr float kToggleAspectRatio = 1.85f;

        template <typename DrawAxisFn>
        bool DrawAxisPair( const char* id, DrawAxisFn&& drawAxis )
        {
            bool changed = false;
            ImGui::PushID( id );

            const auto& metrics = THEME_METRICS();
            const float avail = ImGui::GetContentRegionAvail().x;
            const float axisW = ImGui::CalcTextSize( "X" ).x + metrics.axisLabelGap;
            const float fieldW = std::max( metrics.axisFieldMinWidth, ( avail - axisW * 2.0f - metrics.axisGap ) * 0.5f );

            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted( "X" );
            ImGui::SameLine( 0.0f, metrics.axisLabelGap );
            ImGui::SetNextItemWidth( fieldW );
            changed |= drawAxis( "##x", true );

            ImGui::SameLine( 0.0f, metrics.axisGap );

            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted( "Y" );
            ImGui::SameLine( 0.0f, metrics.axisLabelGap );
            ImGui::SetNextItemWidth( fieldW );
            changed |= drawAxis( "##y", false );

            ImGui::PopID();
            return changed;
        }

        void PushActiveButtonColors( const ImVec4& color )
        {
            ImGui::PushStyleColor( ImGuiCol_Button, color );
            ImGui::PushStyleColor( ImGuiCol_ButtonHovered, color );
            ImGui::PushStyleColor( ImGuiCol_ButtonActive, color );
        }

        int InputTextStringCallback( ImGuiInputTextCallbackData* data )
        {
            if ( data->EventFlag == ImGuiInputTextFlags_CallbackResize )
            {
                auto* str = static_cast<std::string*>( data->UserData );
                str->resize( static_cast<size_t>( data->BufTextLen ) );
                data->Buf = str->data();
            }
            return 0;
        }
    }

    float GetToggleSwitchWidth()
    {
        return ImGui::GetFrameHeight() * kToggleHeightRatio * kToggleAspectRatio;
    }

    bool ToggleSwitch( const char* label, bool* v )
    {
        if ( !v )
            return false;

        const auto& tokens = THEME_TOKENS();
        const float frameHeight = ImGui::GetFrameHeight();
        const float height = frameHeight * kToggleHeightRatio;
        const float width = height * kToggleAspectRatio;
        const float radius = height * 0.5f;

        const char* hashPos = std::strstr( label, "##" );
        const char* labelEnd = hashPos ? hashPos : ( label + std::strlen( label ) );
        const bool hasVisibleLabel = labelEnd > label;
        const float innerSpacing = ImGui::GetStyle().ItemInnerSpacing.x;
        const float labelWidth = hasVisibleLabel
            ? ( innerSpacing + ImGui::CalcTextSize( label, labelEnd ).x )
            : 0.0f;

        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float yOffset = ( frameHeight - height ) * 0.5f;

        const bool clicked = ImGui::InvisibleButton( label, ImVec2{ width + labelWidth, frameHeight } );
        if ( clicked )
            *v = !*v;

        const bool hovered = ImGui::IsItemHovered();
        ImDrawList* drawList = ImGui::GetWindowDrawList();

        const ImVec2 trackMin{ p.x, p.y + yOffset };
        const ImVec2 trackMax{ p.x + width, p.y + yOffset + height };

        const ImU32 trackCol = *v
            ? ImGui::GetColorU32( hovered ? tokens.accentTealHover : tokens.accentTeal )
            : ImGui::GetColorU32( hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg );

        drawList->AddRectFilled( trackMin, trackMax, trackCol, radius );
        if ( !*v )
        {
            drawList->AddRect( trackMin, trackMax, ImGui::GetColorU32( ImGuiCol_Border ), radius );
        }

        const float thumbRadius = radius - 2.0f;
        const float thumbX = *v ? ( trackMax.x - radius ) : ( trackMin.x + radius );
        const float thumbY = trackMin.y + radius;
        const ImU32 thumbCol = *v
            ? ImGui::GetColorU32( tokens.toggleThumb )
            : ImGui::GetColorU32( hovered ? ImGuiCol_Text : ImGuiCol_TextDisabled );

        drawList->AddCircleFilled( ImVec2{ thumbX, thumbY }, thumbRadius, thumbCol );

        if ( hasVisibleLabel )
        {
            const float textY = p.y + ImGui::GetStyle().FramePadding.y;
            drawList->AddText(
                ImVec2{ p.x + width + innerSpacing, textY },
                ImGui::GetColorU32( ImGuiCol_Text ),
                label,
                labelEnd
            );
        }

        return clicked;
    }

    bool ComponentSectionHeader( const char* label, ImGuiTreeNodeFlags flags )
    {
        ImGui::PushStyleVar( ImGuiStyleVar_FramePadding, THEME_METRICS().sectionHeaderPadding );
        const bool open = ImGui::CollapsingHeader( label, flags );
        ImGui::PopStyleVar();
        return open;
    }

    bool BeginPropertyTable( const char* tableId )
    {
        constexpr ImGuiTableFlags flags =
            ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings;
        if ( !ImGui::BeginTable( tableId, 2, flags ) )
            return false;

        const auto& metrics = THEME_METRICS();
        const float labelColWidth = std::max( metrics.propertyLabelMinWidth, ImGui::GetFontSize() * metrics.propertyLabelFontScale );
        ImGui::TableSetupColumn( "##PropLabel", ImGuiTableColumnFlags_WidthFixed, labelColWidth );
        ImGui::TableSetupColumn( "##PropValue", ImGuiTableColumnFlags_WidthStretch );
        return true;
    }

    void PropertyLabel( const char* label )
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex( 0 );
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted( label );
        ImGui::TableSetColumnIndex( 1 );
        ImGui::SetNextItemWidth( -FLT_MIN );
    }

    void EndPropertyTable()
    {
        ImGui::EndTable();
    }

    bool DragFloat2Axis( const char* id, float* x, float* y, float speed,
                         float minVal, float maxVal, const char* format )
    {
        const ImGuiSliderFlags flags = ( minVal < maxVal ) ? ImGuiSliderFlags_AlwaysClamp : ImGuiSliderFlags_None;
        return DrawAxisPair( id, [&]( const char* axisId, bool isX ) {
            return ImGui::DragFloat( axisId, isX ? x : y, speed, minVal, maxVal, format, flags );
        } );
    }

    bool DragInt2Axis( const char* id, int* x, int* y, float speed, int minVal, int maxVal )
    {
        const ImGuiSliderFlags flags = ( minVal < maxVal ) ? ImGuiSliderFlags_AlwaysClamp : ImGuiSliderFlags_None;
        return DrawAxisPair( id, [&]( const char* axisId, bool isX ) {
            return ImGui::DragInt( axisId, isX ? x : y, speed, minVal, maxVal, "%d", flags );
        } );
    }

    bool ColorEdit4U8( const char* id, uint8_t& r, uint8_t& g, uint8_t& b, uint8_t& a )
    {
        float col[4] = { r / 255.f, g / 255.f, b / 255.f, a / 255.f };
        if ( !ImGui::ColorEdit4( id, col, COLOR_PICKER_FLAGS ) )
            return false;

        auto toU8 = []( float c ) {
            return static_cast<uint8_t>( std::lround( std::clamp( c, 0.0f, 1.0f ) * 255.0f ) );
        };

        r = toU8( col[0] );
        g = toU8( col[1] );
        b = toU8( col[2] );
        a = toU8( col[3] );
        return true;
    }

    void ItemTooltip( const char* tooltip, bool allowWhenDisabled )
    {
        if ( !tooltip || tooltip[0] == '\0' )
            return;

        ImGuiHoveredFlags flags = ImGuiHoveredFlags_ForTooltip;
        if ( allowWhenDisabled )
            flags |= ImGuiHoveredFlags_AllowWhenDisabled;

        if ( ImGui::IsItemHovered( flags ) )
            ImGui::SetTooltip( "%s", tooltip );
    }

    bool ActiveButton( const char* label, const ImVec2& size )
    {
        PushActiveButtonColors( THEME_TOKENS().playActiveBg );
        const bool clicked = ImGui::Button( label, size );
        ImGui::PopStyleColor( 3 );
        return clicked;
    }

    bool SelectableButton( const char* label, bool active, const ImVec2& size, const char* tooltip )
    {
        const bool clicked = active ? ActiveButton( label, size ) : ImGui::Button( label, size );
        ItemTooltip( tooltip );
        return clicked && !active;
    }

    void DisabledButton( const char* label, const ImVec2& size, const char* tooltip )
    {
        ImGui::BeginDisabled();
        ImGui::Button( label, size );
        ItemTooltip( tooltip, true );
        ImGui::EndDisabled();
    }

    bool IconToggleButton( const char* iconTrue, const char* iconFalse, bool* v,
                           const ImVec2& size, const char* tooltip )
    {
        if ( !v )
            return false;

        constexpr ImVec4 transparent{ 0.0f, 0.0f, 0.0f, 0.0f };
        const bool wasActive = *v;

        ImGui::PushStyleVar( ImGuiStyleVar_FrameBorderSize, 0.0f );
        ImGui::PushStyleColor( ImGuiCol_Button, transparent );
        ImGui::PushStyleColor( ImGuiCol_ButtonActive, transparent );
        if ( !wasActive )
            ImGui::PushStyleColor( ImGuiCol_Text, THEME_TOKENS().mutedText );

        const bool clicked = ImGui::Button( wasActive ? iconTrue : iconFalse, size );
        if ( clicked )
            *v = !wasActive;

        if ( !wasActive )
            ImGui::PopStyleColor();
        ImGui::PopStyleColor( 2 );
        ImGui::PopStyleVar();

        ItemTooltip( tooltip );
        return clicked;
    }

    bool ActiveImageButton( const char* strId, ImTextureID userTextureId, const ImVec2& imageSize,
                            bool active, const ImVec4& activeColor )
    {
        if ( active )
            PushActiveButtonColors( activeColor );

        const bool clicked = ImGui::ImageButton( strId, userTextureId, imageSize );

        if ( active )
            ImGui::PopStyleColor( 3 );

        return clicked;
    }

    bool InputTextString( const char* id, std::string& value, ImGuiInputTextFlags flags )
    {
        flags |= ImGuiInputTextFlags_CallbackResize;
        return ImGui::InputText(
            id,
            value.data(),
            value.capacity() + 1,
            flags,
            InputTextStringCallback,
            &value );
    }
}
