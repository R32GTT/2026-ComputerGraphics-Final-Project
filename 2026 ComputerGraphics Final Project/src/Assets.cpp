#include "Assets.h"

#include <iostream>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace
{
    std::filesystem::path g_root;

    bool IsAssetRoot(const std::filesystem::path& candidate)
    {
        std::error_code error;
        return std::filesystem::is_regular_file(candidate / "assets" / "shaders" / "basic.vert", error);
    }

    std::filesystem::path SearchUpwards(std::filesystem::path start)
    {
        std::error_code error;
        start = std::filesystem::absolute(start, error);
        if (error)
        {
            return {};
        }

        for (int depth = 0; depth < 8; ++depth)
        {
            if (IsAssetRoot(start))
            {
                return start;
            }

            const std::filesystem::path parent = start.parent_path();
            if (parent.empty() || parent == start)
            {
                break;
            }
            start = parent;
        }

        return {};
    }
}

void Assets::Initialize(const char* executablePath)
{
    g_root.clear();

    std::vector<std::filesystem::path> starts;
    std::error_code error;
    starts.push_back(std::filesystem::current_path(error));

    if (executablePath != nullptr && executablePath[0] != '\0')
    {
        std::filesystem::path executable(executablePath);
        if (executable.is_relative())
        {
            executable = std::filesystem::absolute(executable, error);
        }
        starts.push_back(executable.parent_path());
    }

    for (const std::filesystem::path& start : starts)
    {
        g_root = SearchUpwards(start);
        if (!g_root.empty())
        {
            break;
        }
    }

    if (g_root.empty())
    {
        throw std::runtime_error(
            "Could not find the assets folder. Run the executable from the repository or "
            "from the Visual Studio project directory.");
    }

    std::cout << "[Assets] Root: " << g_root.string() << '\n';
}

const std::filesystem::path& Assets::Root()
{
    if (g_root.empty())
    {
        throw std::runtime_error("Assets::Initialize() was not called.");
    }
    return g_root;
}

std::filesystem::path Assets::Get(const std::filesystem::path& relativePath)
{
    return Root() / "assets" / relativePath;
}
