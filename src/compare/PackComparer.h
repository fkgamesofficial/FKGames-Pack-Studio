#pragma once

#include "core/Types.h"

#include <filesystem>
#include <string>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

enum class DiffKind { Added, Removed, Modified, SizeOnly };

struct PackDiffEntry {
    DiffKind kind{};
    std::string path;
    std::uint64_t sizeA{0};
    std::uint64_t sizeB{0};
    std::string hashA;
    std::string hashB;
};

class PackComparer {
public:
    Result<std::vector<PackDiffEntry>> compare(const fs::path& a,
                                               const fs::path& b) const;
};

} // namespace fkgames
