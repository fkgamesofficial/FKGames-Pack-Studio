#pragma once

#include "core/Types.h"
#include "format/eter/EterKeys.h"
#include "util/CancelToken.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace fkgames::eter {

namespace fs = std::filesystem;

struct EixRecord {
    std::uint32_t id{0};
    std::string name;
    std::uint32_t alignedSize{0};    ///< +0xAC
    std::uint32_t encryptedSize{0};  ///< +0xB0
    std::uint32_t unknownB4{0};      ///< CRC değil
    std::uint32_t epkOffset{0};      ///< +0xB8
    std::uint32_t type{0};           ///< +0xBC
};

struct EixIndex {
    std::uint32_t version{0};
    std::vector<EixRecord> records;
};

class EixIndexParser {
public:
    explicit EixIndexParser(EterKeys keys = verifiedType2Keys()) : keys_(keys) {}

    Result<EixIndex> parse(const fs::path& eixPath,
                           const CancelToken* cancel = nullptr) const;
    Result<EixIndex> parseDecoded(const std::vector<std::uint8_t>& plain,
                                  const std::string& label = "index",
                                  const CancelToken* cancel = nullptr) const;

private:
    EterKeys keys_;
};

} // namespace fkgames::eter
