#include "editor/utilities/ProfilerLauncher.h"

#include <Logger/Logger.h>
#include <filesystem>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace otterus_editor
{
#if defined( OTTERUS_ENABLE_PROFILING ) && defined( _WIN32 )
    struct TracyProcessHandle
    {
        HANDLE handle{ nullptr };

        ~TracyProcessHandle()
        {
            Reset();
        }

        void Reset( HANDLE newHandle = nullptr )
        {
            if ( handle )
                CloseHandle( handle );
            handle = newHandle;
        }

        bool IsRunning()
        {
            if ( !handle )
                return false;

            if ( WaitForSingleObject( handle, 0 ) == WAIT_TIMEOUT )
                return true;

            Reset();
            return false;
        }
    };

    static TracyProcessHandle g_TracyProcess{};

    static std::filesystem::path FindTracyProfilerExecutable()
    {
#ifdef OTTERUS_TRACY_PROFILER_PATH
        const std::filesystem::path bundledPath{ OTTERUS_TRACY_PROFILER_PATH };
        if ( std::filesystem::exists( bundledPath ) )
            return bundledPath;
#endif

        wchar_t foundPath[ MAX_PATH ]{};
        if ( SearchPathW( nullptr, L"tracy-profiler.exe", nullptr, MAX_PATH, foundPath, nullptr ) > 0 )
            return std::filesystem::path{ foundPath };

        return {};
    }
#endif

    bool IsTracyProfilerRunning()
    {
#if defined( OTTERUS_ENABLE_PROFILING ) && defined( _WIN32 )
        return g_TracyProcess.IsRunning();
#else
        return false;
#endif
    }

    bool LaunchTracyProfiler()
    {
#ifndef OTTERUS_ENABLE_PROFILING
        OTTERUS_WARN( "Profiling is disabled in this build." );
        return false;
#elif !defined( _WIN32 )
        OTTERUS_WARN( "Launching Tracy Profiler from the editor is currently only supported on Windows." );
        return false;
#else
        if ( g_TracyProcess.IsRunning() )
        {
            OTTERUS_LOG( "Tracy Profiler is already running." );
            return true;
        }

        const std::filesystem::path profilerPath = FindTracyProfilerExecutable();
        if ( profilerPath.empty() )
        {
#ifdef OTTERUS_TRACY_VERSION
            OTTERUS_ERROR(
                "Tracy Profiler v{} not found. Enable OTTERUS_DOWNLOAD_TRACY_PROFILER in CMake or add tracy-profiler.exe to PATH.",
                OTTERUS_TRACY_VERSION );
#else
            OTTERUS_ERROR( "Tracy Profiler not found. Enable OTTERUS_DOWNLOAD_TRACY_PROFILER in CMake or add tracy-profiler.exe to PATH." );
#endif
            return false;
        }

        std::wstring cmdLine = L"\"" + profilerPath.wstring() + L"\" -a 127.0.0.1";
        const std::wstring workDir = profilerPath.parent_path().wstring();

        STARTUPINFOW startupInfo{};
        startupInfo.cb = sizeof( startupInfo );
        PROCESS_INFORMATION processInfo{};

        if ( !CreateProcessW(
                 nullptr,
                 cmdLine.data(),
                 nullptr,
                 nullptr,
                 FALSE,
                 0,
                 nullptr,
                 workDir.c_str(),
                 &startupInfo,
                 &processInfo ) )
        {
            OTTERUS_ERROR( "Failed to launch Tracy Profiler (error {}).", GetLastError() );
            return false;
        }

        CloseHandle( processInfo.hThread );
        g_TracyProcess.Reset( processInfo.hProcess );
        return true;
#endif
    }
}
