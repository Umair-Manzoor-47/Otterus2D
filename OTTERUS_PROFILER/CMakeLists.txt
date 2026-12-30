# Pinned Tracy version (shared by the C++ client library and the prebuilt GUI)
set(OTTERUS_TRACY_VERSION "0.15.1")
set(OTTERUS_TRACY_WINDOWS_ZIP_SHA256 "1FD17683DC6B3ABE9FAB5C61FB9A65D1B752BA642EAB4C47FA4096BAC9EF6443")

# Profiling build flags
option(OTTERUS_ENABLE_PROFILING "Enable Tracy CPU profiling" ON)
option(OTTERUS_PROFILING_ON_DEMAND "Only collect data while the Tracy GUI is connected" ON)
option(OTTERUS_ENABLE_RUNTIME_PROFILING "Also start profiling in Release standalone builds" OFF)
option(OTTERUS_DOWNLOAD_TRACY_PROFILER "Download matching prebuilt Tracy GUI into the build directory (Windows)" ${WIN32})

# Header-only target exposing <Profiler/Profiler.h>
add_library(OTTERUS_PROFILER INTERFACE
    include/Profiler/Profiler.h
)

target_include_directories(OTTERUS_PROFILER INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

if(NOT OTTERUS_ENABLE_PROFILING)
    return()
endif()

include(FetchContent)

# Configure Tracy client options before FetchContent builds it
set(TRACY_ENABLE ON CACHE BOOL "" FORCE)
set(TRACY_ON_DEMAND ${OTTERUS_PROFILING_ON_DEMAND} CACHE BOOL "" FORCE)
set(TRACY_MANUAL_LIFETIME ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    tracy
    GIT_REPOSITORY https://github.com/wolfpld/tracy.git
    GIT_TAG        "v${OTTERUS_TRACY_VERSION}"
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(tracy)

target_link_libraries(OTTERUS_PROFILER INTERFACE Tracy::TracyClient)
target_compile_definitions(OTTERUS_PROFILER INTERFACE OTTERUS_ENABLE_PROFILING)

# Store tool metadata as target properties so only OTTERUS_EDITOR consumes them
set_target_properties(OTTERUS_PROFILER PROPERTIES
    OTTERUS_TRACY_VERSION "${OTTERUS_TRACY_VERSION}"
)

# Download the matching prebuilt Tracy GUI zip into the build directory (no manual setup required)
if(WIN32 AND OTTERUS_DOWNLOAD_TRACY_PROFILER)
    FetchContent_Declare(
        tracy_profiler
        URL      "https://github.com/wolfpld/tracy/releases/download/v${OTTERUS_TRACY_VERSION}/windows-${OTTERUS_TRACY_VERSION}.zip"
        URL_HASH "SHA256=${OTTERUS_TRACY_WINDOWS_ZIP_SHA256}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(tracy_profiler)

    set_target_properties(OTTERUS_PROFILER PROPERTIES
        OTTERUS_TRACY_PROFILER_PATH "${tracy_profiler_SOURCE_DIR}/tracy-profiler.exe"
    )
endif()
