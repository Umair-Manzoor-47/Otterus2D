add_executable(OTTERUS_RUNTIME
    src/RuntimeApp.h
    src/RuntimeApp.cpp
    src/main.cpp
)

target_include_directories(OTTERUS_RUNTIME PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(OTTERUS_RUNTIME PRIVATE
    OTTERUS_CORE
)

if(OTTERUS_ENABLE_PROFILING AND OTTERUS_ENABLE_RUNTIME_PROFILING)
    target_compile_definitions(OTTERUS_RUNTIME PRIVATE OTTERUS_ENABLE_RUNTIME_PROFILING)
endif()

add_custom_command(TARGET OTTERUS_RUNTIME POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:OTTERUS_RUNTIME>
        "$<TARGET_FILE_DIR:OTTERUS_RUNTIME>"
    COMMAND_EXPAND_LISTS
    COMMENT "Copying runtime DLLs for OTTERUS_RUNTIME..."
)
