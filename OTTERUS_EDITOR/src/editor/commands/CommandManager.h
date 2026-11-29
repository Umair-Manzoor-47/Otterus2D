#pragma once
#include "AbstractCommandManager.h"
#include "cmds/CreateTileToolCmds.h"
//TODO: Must have all necessary commands as needed

namespace otterus_editor{

    using UndoableCommands = VarCommands<CreateTileToolAddCmd/*OTHER Command Types*/>;
    class CommandManager: public AbstractCommandManager<CreateTileToolAddCmd/*OTHER Command Types*/>
    {

    };

}
