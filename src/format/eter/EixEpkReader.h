#pragma once

#include "format/IPackFormat.h"
#include "format/eter/EixIndexParser.h"
#include "format/eter/EterKeys.h"
#include "util/CancelToken.h"

#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

namespace fkgames {

class EixEpkFormat final : public IPackFormat {
public:
    std::string name() const override { return "EterPack (EIX/EPK) type 2"; }
    std::string id() const override { return "eterpack-type2"; }
    PackKind kind() const override { return PackKind::EterPack; }
    PackFormatCapabilities capabilities() const override;
    bool canHandle(const fs::path& path) const override;
    FormatProbeResult probe(const fs::path& path,
                            const std::vector<std::uint8_t>& headerWindow) const override;
    Result<std::vector<PackEntryInfo>> listEntries(const fs::path& path) const override;
    Result<bool> extractAll(const fs::path& path, const fs::path& outputDir) const override;
    Result<bool> createFromDirectory(const fs::path& sourceDir, const fs::path& outputPath,
                                     const PackWriteOptions& options) const override;

    /// Tek kayıt. IPackFormat'ta yok; create hâlâ NotImplemented.
    Result<std::vector<std::uint8_t>> extractEntry(
        const fs::path& path, std::uint32_t id,
        const CancelToken* cancel = nullptr) const;
};

class EixEpkReader {
public:
    explicit EixEpkReader(eter::EterKeys keys = eter::verifiedType2Keys());

    static Result<std::pair<fs::path, fs::path>> resolveVerifiedPair(const fs::path& anyPath);
    Result<bool> open(const fs::path& eixPath, const fs::path& epkPath);
    Result<std::vector<PackEntryInfo>> listEntries(
        const CancelToken* cancel = nullptr) const;
    Result<std::vector<std::uint8_t>> extractEntry(
        std::uint32_t id, const CancelToken* cancel = nullptr) const;
    Result<bool> extractAll(
        const fs::path& outputDir,
        const CancelToken* cancel = nullptr,
        const std::function<void(std::size_t done, std::size_t total)>& onProgress = {}) const;

    const eter::EixIndex& index() const { return index_; }

private:
    eter::EterKeys keys_;
    fs::path eixPath_;
    fs::path epkPath_;
    eter::EixIndex index_;
    bool open_{false};
};

} // namespace fkgames
