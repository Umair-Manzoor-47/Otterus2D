#pragma once

#include <imgui.h>

#define THEME_TOKENS() otterus_editor::EditorTheme::GetTokens()
#define THEME_METRICS() otterus_editor::EditorTheme::GetMetrics()

namespace otterus_editor
{
    struct ThemeTokens
    {
        ImVec4 accentTeal{ 0.28f, 0.66f, 0.60f, 1.0f };
        ImVec4 accentTealHover{ 0.39f, 0.77f, 0.71f, 1.0f };
        ImVec4 toggleThumb{ 0.96f, 0.94f, 0.91f, 1.0f };

        ImVec4 selectionBg{ 0.28f, 0.66f, 0.60f, 0.30f };
        ImVec4 playActiveBg{ 0.28f, 0.66f, 0.60f, 0.45f };
        ImVec4 stopActiveBg{ 0.84f, 0.55f, 0.31f, 0.38f };

        ImVec4 filterInfoActiveBg{ 0.30f, 0.34f, 0.39f, 1.0f };
        ImVec4 filterWarnActiveBg{ 0.53f, 0.35f, 0.11f, 1.0f };
        ImVec4 filterErrorActiveBg{ 0.51f, 0.10f, 0.10f, 1.0f };

        ImVec4 infoColor{ 0.94f, 0.95f, 0.96f, 1.0f };
        ImVec4 warnColor{ 0.96f, 0.78f, 0.26f, 1.0f };
        ImVec4 errorColor{ 0.92f, 0.34f, 0.34f, 1.0f };
        ImVec4 mutedText{ 0.51f, 0.56f, 0.61f, 1.0f };
        ImVec4 highlightText{ 0.39f, 0.77f, 0.71f, 1.0f };

        ImVec4 sceneViewportClear{ 0.0f, 0.0f, 0.0f, 1.0f };
        ImVec4 tilemapViewportClear{ 0.1f, 0.1f, 0.1f, 1.0f };
    };

    struct ThemeMetrics
    {
        float initialWindowScale = 0.85f;
        int minWindowWidth = 960;
        int minWindowHeight = 540;

        float fontSize = 19.0f;
        float iconFontSize = 16.0f;
        float iconGlyphOffsetY = 1.0f;
        float toolbarIconScale = 0.35f;
        ImVec2 toolbarButtonSize{ 32.0f, 32.0f };
        ImVec2 iconButtonSize{ 24.0f, 24.0f };
        float toolbarItemGap = 4.0f;
        float toolbarGroupGap = 16.0f;

        float propertyLabelMinWidth = 100.0f;
        float propertyLabelFontScale = 6.5f;
        float axisFieldMinWidth = 16.0f;
        float axisGap = 8.0f;
        float axisLabelGap = 4.0f;
        ImVec2 sectionHeaderPadding{ 6.0f, 5.0f };
    };

    class EditorTheme
    {
    public:
        static void Apply();
        static void ConfigureFonts( ImGuiIO& io );
        static const ThemeTokens& GetTokens();
        static const ThemeMetrics& GetMetrics();
    };
}
