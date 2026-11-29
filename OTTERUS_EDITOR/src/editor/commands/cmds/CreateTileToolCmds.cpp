#include "CreateTileToolCmds.h"
#include "Core/ECS/Registry.h"
#include "Core/ECS/Components/AllComponents.h"

#include "editor/utilities/EditorUtilities.h"
#include "Logger/Logger.h"

namespace otterus_editor
{
    void CreateTileToolAddCmd::undo() {
        OTTERUS_LOG("UNDO: From CreateTileTool");
    }

    void CreateTileToolAddCmd::redo() {
        OTTERUS_LOG("REDO: From CreateTileTool");

    }
}
