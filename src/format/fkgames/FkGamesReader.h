#pragma once

#include "format/IPackFormat.h"
#include <cstdint>
#include <vector>

namespace fkgames {

class FkGamesFormat final : public IPackFormat {
public:
    std::string name() const override { return "FKGames Pack (.fkgames v1)"; }
    std::string id() const override { return "fkgames-v1"; }
    PackKind kind() const override { return PackKind::FkGames; }
    PackFormatCapabilities capabilities() const override;
    bool canHandle(const fs::path& path) const override;
    FormatProbeResult probe(const fs::path& path,
                            const std::vector<std::uint8_t>& headerWindow) const override;
    Result<std::vector<PackEntryInfo>> listEntries(const fs::path& path) const override;
    Result<bool> extractAll(const fs::path& path, const fs::path& outputDir) const override;
    Result<std::vector<std::uint8_t>> readEntry(const fs::path& path, const std::string& name) const;
    Result<bool> extractIndices(const fs::path& path, const fs::path& outputDir,
                                const std::vector<std::size_t>& indices) const;
    Result<bool> createFromDirectory(const fs::path& sourceDir, const fs::path& outputPath,
                                     const PackWriteOptions& options) const override;
};

class FkGamesReader {
public:
    Result<bool> open(const fs::path& path);
};

} // namespace fkgames
