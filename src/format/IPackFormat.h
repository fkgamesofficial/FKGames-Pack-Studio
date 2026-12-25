#pragma once

#include "core/Types.h"

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

struct PackFormatCapabilities {
    bool canListEntries{false};
    bool canExtract{false};
    bool canCreate{false};
    bool canVerifySignature{false};
    std::string notes;
};

enum class FormatProbeStatus {
    NotApplicable,
    Unverified,
    Rejected,
    Verified
};

struct FormatProbeResult {
    FormatProbeStatus status{FormatProbeStatus::NotApplicable};
    int confidence0to100{0};
    std::string reason;
};

class IPackFormat {
public:
    virtual ~IPackFormat() = default;

    virtual std::string name() const = 0;
    virtual std::string id() const = 0;
    virtual PackKind kind() const = 0;
    virtual PackFormatCapabilities capabilities() const = 0;
    virtual bool canHandle(const fs::path& path) const = 0;
    virtual FormatProbeResult probe(
        const fs::path& path,
        const std::vector<std::uint8_t>& headerWindow) const = 0;
    virtual Result<std::vector<PackEntryInfo>> listEntries(
        const fs::path& path) const = 0;
    virtual Result<bool> extractAll(const fs::path& path,
                                    const fs::path& outputDir) const = 0;
    virtual Result<bool> createFromDirectory(
        const fs::path& sourceDir, const fs::path& outputPath,
        const PackWriteOptions& options) const = 0;
};

} // namespace fkgames
