#pragma once

#include "format/IPackFormat.h"
#include "format/mdp/MdpReader.h"

namespace fkgames {

class MdpMdxFormat final : public IPackFormat {
public:
    std::string name() const override { return "Ruby MDP/MDX (Type 2)"; }
    std::string id() const override { return "ruby-mdp-mdx"; }
    PackKind kind() const override { return PackKind::Unknown; }
    PackFormatCapabilities capabilities() const override;
    bool canHandle(const fs::path& path) const override;
    FormatProbeResult probe(const fs::path& path,
                            const std::vector<std::uint8_t>& headerWindow) const override;
    Result<std::vector<PackEntryInfo>> listEntries(const fs::path& path) const override;
    Result<bool> extractAll(const fs::path& path, const fs::path& outputDir) const override;
    Result<bool> createFromDirectory(const fs::path& sourceDir, const fs::path& outputPath,
                                     const PackWriteOptions& options) const override;

private:
    static Result<std::pair<fs::path, fs::path>> resolvePair(const fs::path& anyPath);
};

} // namespace fkgames
