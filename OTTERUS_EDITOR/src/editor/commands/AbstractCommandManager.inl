#pragma once
#include "AbstractCommandManager.h"

namespace otterus_editor{

    template<CommandType ... Cmds>
    inline void AbstractCommandManager<Cmds...>::Undo() {
        if (m_UndoStack.empty()) {
            return;
        }
        RunUndo(m_UndoStack.top());
        m_RedoStack.push( m_UndoStack.top() );
        m_UndoStack.pop();
    }

    template<CommandType ... Cmds>
    inline void AbstractCommandManager<Cmds...>::Redo() {
        if (m_RedoStack.empty()) {
            return;
        }
        RunRedo(m_RedoStack.top());
        m_UndoStack.push( m_RedoStack.top() );
        m_RedoStack.pop();
    }

    template<CommandType ... Cmds>
    inline void AbstractCommandManager<Cmds...>::Clear() {
        m_UndoStack = {};
        m_RedoStack = {};
    }

    template<CommandType ... Cmds>
    inline void AbstractCommandManager<Cmds...>::Execute(VarCommands<Cmds...> &undoableVariant) {

        m_RedoStack = {};
        m_UndoStack.push( std::move(undoableVariant) );

    }

    template<CommandType ... Cmds>
    inline void AbstractCommandManager<Cmds...>::RunUndo(VarCommands<Cmds...> &undoVariant) {
        std::visit( [&] (auto&& val) { RunUndoImpl(val); }, undoVariant );
    }

    template<CommandType ... Cmds>
    template<CommandType TCmd>
    inline void AbstractCommandManager<Cmds...>::RunUndoImpl(TCmd &undoCmd) {
        undoCmd.undo();
    }

    template<CommandType ... Cmds>
    inline void AbstractCommandManager<Cmds...>::RunRedo(VarCommands<Cmds...> &redoVariant) {
        std::visit( [&] (auto&& val) { RunRedoImpl(val); }, redoVariant );
    }

    template<CommandType ... Cmds>
    template<CommandType TCmd>
    inline void AbstractCommandManager<Cmds...>::RunRedoImpl(TCmd &redoCmd) {
        redoCmd.redo();
    }
}
