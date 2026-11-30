#pragma once
#include "AbstractCommandManager.h"
#include "cmds/CreateTileToolCmds.h"
#include "cmds/RectToolCmds.h"
//TODO: Must have all necessary commands as needed

namespace otterus_editor{

    using UndoableCommands = VarCommands<CreateTileToolAddCmd, CreateTileToolRemoveCmd,
                                         RectToolAddTilesCmd, RectToolRemoveTilesCmd/*OTHER Command Types*/>;
    class CommandManager: public AbstractCommandManager<CreateTileToolAddCmd, CreateTileToolRemoveCmd,
                                                        RectToolAddTilesCmd, RectToolRemoveTilesCmd/*OTHER Command Types*/>
    {

    };

}
