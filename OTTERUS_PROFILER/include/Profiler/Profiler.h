#pragma once

#ifdef OTTERUS_ENABLE_PROFILING
    #include <tracy/Tracy.hpp>

    #define OTTERUS_PROFILE_CONCAT_IMPL(a, b) a##b
    #define OTTERUS_PROFILE_CONCAT(a, b)      OTTERUS_PROFILE_CONCAT_IMPL(a, b)

    #define OTTERUS_PROFILE_STARTUP()         do { if ( !TracyIsStarted ) { tracy::StartupProfiler(); } } while ( 0 )
    #define OTTERUS_PROFILE_SHUTDOWN()        do { if ( TracyIsStarted ) { tracy::ShutdownProfiler(); } } while ( 0 )
    #define OTTERUS_PROFILE_FRAME()           do { if ( TracyIsStarted ) { FrameMark; } } while ( 0 )
    #define OTTERUS_PROFILE_SCOPE()           ZoneNamed( OTTERUS_PROFILE_CONCAT( _otterus_profile_zone_, __LINE__ ), TracyIsStarted )
    #define OTTERUS_PROFILE_SCOPE_N(name)     ZoneNamedN( OTTERUS_PROFILE_CONCAT( _otterus_profile_zone_, __LINE__ ), name, TracyIsStarted )
#else
    #define OTTERUS_PROFILE_STARTUP()         ((void)0)
    #define OTTERUS_PROFILE_SHUTDOWN()        ((void)0)
    #define OTTERUS_PROFILE_FRAME()           ((void)0)
    #define OTTERUS_PROFILE_SCOPE()           ((void)0)
    #define OTTERUS_PROFILE_SCOPE_N(name)     ((void)0)
#endif
