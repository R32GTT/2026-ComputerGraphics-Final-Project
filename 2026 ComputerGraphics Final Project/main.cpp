#include "src/App.h"
#include "src/Assets.h"

#include <cstdio>
#include <exception>

int main(int argc, char** argv)
{
    (void)argc;

    try
    {
        Assets::Initialize(argc > 0 ? argv[0] : nullptr);
        App app;
        app.Initialize();
        app.Run();
        return 0;
    }
    catch (const std::exception& exception)
    {
        std::fprintf(stderr, "Fatal error: %s\n", exception.what());
        return 1;
    }
}
