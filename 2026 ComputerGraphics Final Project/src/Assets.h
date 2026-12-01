#pragma once

#include <filesystem>

namespace Assets
{
    // Finds the project root (the folder that contains assets/) and caches it.
    // Assets::Get("shaders/basic.vert") resolves to <root>/assets/shaders/basic.vert.
    // executablePath is normally argv[0].
    void Initialize(const char* executablePath);

    const std::filesystem::path& Root();
    std::filesystem::path Get(const std::filesystem::path& relativePath);
}
