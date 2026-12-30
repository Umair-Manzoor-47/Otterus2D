add_executable(OTTERUS_EDITOR
    src/Application.cpp
    src/Application.h
    src/editor/systems/GridSystem.h
    src/editor/systems/GridSystem.cpp

    src/editor/displays/IDisplay.h
    src/editor/displays/LogDisplay.cpp
    src/editor/displays/LogDisplay.h
    src/editor/displays/SceneDisplay.cpp
    src/editor/displays/SceneDisplay.h
    src/editor/displays/AddTilesetModal.h
    src/editor/displays/AddTilesetModal.cpp
    src/editor/displays/BuildModal.h
    src/editor/displays/BuildModal.cpp
    src/editor/displays/TilesetDisplay.h
    src/editor/displays/TilesetDisplay.cpp
    src/editor/displays/TilemapDisplay.h
    src/editor/displays/TilemapDisplay.cpp
    src/editor/displays/AssetDisplay.h
    src/editor/displays/AssetDisplay.cpp
    src/editor/displays/MenuDisplay.h
    src/editor/displays/MenuDisplay.cpp
    src/editor/displays/TileDetailsDisplay.h
    src/editor/displays/TileDetailsDisplay.cpp
    src/editor/displays/SceneHierarchyDisplay.h
    src/editor/displays/SceneHierarchyDisplay.cpp

    src/editor/scene/SceneObject.h
    src/editor/scene/SceneObject.cpp
    src/editor/scene/SceneManager.h
    src/editor/scene/SceneManager.cpp

    # Build
    src/editor/build/BuildSettings.h
    src/editor/build/GameExporter.h
    src/editor/build/GameExporter.cpp

    src/editor/utilities/EditorUtilities.h
    src/editor/utilities/editor_textures.h
    src/editor/utilities/EditorFrameBuffer.h
    src/editor/utilities/EditorTheme.h
    src/editor/utilities/EditorTheme.cpp
    src/editor/utilities/ImGuiUtils.h
    src/editor/utilities/ImGuiUtils.cpp
    src/editor/utilities/ProfilerLauncher.h
    src/editor/utilities/ProfilerLauncher.cpp
    src/editor/utilities/DrawComponentUtils.h
    src/editor/utilities/DrawComponentUtils.inl
    src/editor/utilities/DrawComponentUtils.cpp

    #Tools
    src/editor/tools/AbstractTool.h
    src/editor/tools/AbstractTool.cpp
    src/editor/tools/TileTool.h
    src/editor/tools/TileTool.cpp
    src/editor/tools/CreateTileTool.h
    src/editor/tools/CreateTileTool.cpp
    src/editor/tools/RectFillTool.h
    src/editor/tools/RectFillTool.cpp
    src/editor/tools/ToolAccessories.h
    src/editor/tools/ToolManager.h
    src/editor/tools/ToolManager.cpp

    # Gizmos
    src/editor/tools/gizmos/Gizmo.h
    src/editor/tools/gizmos/Gizmo.cpp
    src/editor/tools/gizmos/TranslateGizmo.h
    src/editor/tools/gizmos/TranslateGizmo.cpp
    src/editor/tools/gizmos/ScaleGizmo.h
    src/editor/tools/gizmos/ScaleGizmo.cpp
    src/editor/tools/gizmos/RotateGizmo.h
    src/editor/tools/gizmos/RotateGizmo.cpp

    #Commands
    src/editor/commands/AbstractCommandManager.h
    src/editor/commands/AbstractCommandManager.inl
    src/editor/commands/CommandManager.h

    src/editor/commands/cmds/CreateTileToolCmds.h
    src/editor/commands/cmds/CreateTileToolCmds.cpp
    src/editor/commands/cmds/RectToolCmds.h
    src/editor/commands/cmds/RectToolCmds.cpp

    src/editor/utilities/Fonts/IconsFontAwesome5.h

    src/main.cpp
)

target_include_directories(OTTERUS_EDITOR PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(OTTERUS_EDITOR PRIVATE
    OTTERUS_CORE
    OTTERUS_FILESYSTEM
    ImGui
)

if(OTTERUS_ENABLE_PROFILING)
    get_target_property(_tracy_version OTTERUS_PROFILER OTTERUS_TRACY_VERSION)
    get_target_property(_tracy_gui_path OTTERUS_PROFILER OTTERUS_TRACY_PROFILER_PATH)

    if(_tracy_version)
        target_compile_definitions(OTTERUS_EDITOR PRIVATE OTTERUS_TRACY_VERSION="${_tracy_version}")
    endif()
    if(_tracy_gui_path)
        target_compile_definitions(OTTERUS_EDITOR PRIVATE OTTERUS_TRACY_PROFILER_PATH="${_tracy_gui_path}")
    endif()
endif()

add_dependencies(OTTERUS_EDITOR OTTERUS_RUNTIME)


# Copy runtime DLLs and assets to output directory
add_custom_command(TARGET OTTERUS_EDITOR POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:OTTERUS_EDITOR>
        "$<TARGET_FILE_DIR:OTTERUS_EDITOR>"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:OTTERUS_EDITOR>/assets"
    COMMAND_EXPAND_LISTS
    COMMENT "Copying runtime DLLs and assets to output directory..."
)
set_target_properties(OTTERUS_EDITOR PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
