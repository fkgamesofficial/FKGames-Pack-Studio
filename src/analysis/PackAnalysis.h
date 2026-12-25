#pragma once

#include "core/Types.h"
#include "util/CancelToken.h"

#include <cstdint>
#include <functional>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

enum class ObservationConfidence {
    Measured,   ///< Doğrudan ölçüldü (boyut, hash, bayt)
    Heuristic,  ///< İpucu; kesin değil
    Unknown     ///< Bilinmiyor / yetersiz veri
};

struct ByteObservation {
    std::string label;
    std::string value;
    ObservationConfidence confidence{ObservationConfidence::Unknown};
    std::string note; ///< "kesin değil", "kamuya açık FourCC ipucu" vb.
};

struct SignatureHit {
    std::string name;
    std::size_t offset{0};
    std::string matchedHex;
    ObservationConfidence confidence{ObservationConfidence::Heuristic};
    std::string note;
};

struct StructuralHint {
    std::string description;
    ObservationConfidence confidence{ObservationConfidence::Heuristic};
    std::string note;
};

struct FileAnalysis {
    fs::path path;
    bool exists{false};
    bool readable{false};
    std::uint64_t sizeBytes{0};
    std::string sha256Hex;
    std::vector<std::uint8_t> headerBytes; ///< ilk N bayt
    std::string headerHex;
    std::string headerAsciiPreview;
    std::vector<SignatureHit> signatures;
    std::vector<ByteObservation> observations;
    std::vector<StructuralHint> structuralHints;
    std::vector<std::string> warnings;
};

struct PairAnalysis {
    FileAnalysis eix;
    FileAnalysis epk;
    bool namesSuggestPair{false}; ///< aynı stem, .eix/.epk
    std::string pairNote;
    std::vector<std::string> warnings;
};

struct HexDumpOptions {
    std::uint64_t offset{0};
    std::size_t length{256};
    std::size_t bytesPerLine{16};
};

/**
 * Salt okunur pack dosya analizi.
 * Format parse / extract YOK. Varsayımla indeks veya şifre çözümü YOK.
 */
class PackAnalyzer {
public:
    static constexpr std::size_t kDefaultHeaderBytes = 64;

    Result<FileAnalysis> analyzeFile(const fs::path& path,
                                     std::size_t headerBytes = kDefaultHeaderBytes,
                                     CancelToken* cancel = nullptr,
                                     std::function<void(const std::string& stage, int percent)> progress = nullptr) const;

    Result<PairAnalysis> analyzePair(const fs::path& eixPath,
                                     const fs::path& epkPath,
                                     CancelToken* cancel = nullptr,
                                     std::function<void(const std::string& stage, int percent)> progress = nullptr) const;

    /// Salt okunur hex dökümü (dosyayı değiştirmez). CancelToken ile cooperative iptal.
    Result<std::string> hexDump(const fs::path& path,
                                const HexDumpOptions& options,
                                CancelToken* cancel = nullptr) const;

    Result<bool> exportReportTxt(const PairAnalysis& report,
                                 const fs::path& outPath) const;
    Result<bool> exportReportJson(const PairAnalysis& report,
                                  const fs::path& outPath) const;

    Result<bool> exportFileReportTxt(const FileAnalysis& report,
                                     const fs::path& outPath) const;
    Result<bool> exportFileReportJson(const FileAnalysis& report,
                                      const fs::path& outPath) const;
};

} // namespace fkgames
