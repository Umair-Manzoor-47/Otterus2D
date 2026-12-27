#pragma once

#include "editor/build/BuildSettings.h"

#include <string>
#include <vector>

namespace otterus_editor
{
    class BuildModal
    {
    private:
        static constexpr const char* POPUP_ID = "Build Settings";
        static constexpr float MODAL_WIDTH = 560.f;

        bool m_OpenRequested{ false };
        // TODO(build): Persist BuildSettings per project so settings survive editor restarts.
        BuildSettings m_Settings{};
        std::string m_Error{};
        std::string m_StatusMessage{};

    private:
        void ClearFeedback();
        void SyncDefaultsFromActiveScene();
        bool ValidateSettings();

        bool DrawPathRow( const char* label, const char* inputId, const char* buttonId,
                          std::string& value, const char* tooltip, const char* dialogTitle,
                          const std::vector<const char*>& filters = {}, const char* filterDesc = "" );
        bool DrawGameSection();
        bool DrawWindowSection();
        bool DrawOutputSection();

    public:
        BuildModal() = default;
        ~BuildModal() = default;

        void Open();
        void Draw();
        bool InitiateBuild();
    };
}
