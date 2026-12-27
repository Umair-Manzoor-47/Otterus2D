#define SDL_MAIN_HANDLED 1
#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifdef _WIN32
#include <Windows.h>
#endif

#include "RuntimeApp.h"

int main()
{
#ifdef _WIN32
#ifndef NDEBUG
    ShowWindow( GetConsoleWindow(), SW_SHOW );
#else
    // TODO(standalone): Switch Release builds to WIN32_EXECUTABLE in CMake to eliminate the brief console flash on Windows.
    ShowWindow( GetConsoleWindow(), SW_HIDE );
#endif
#endif

    otterus_runtime::RuntimeApp app{};
    return app.Run() ? 0 : 1;
}
