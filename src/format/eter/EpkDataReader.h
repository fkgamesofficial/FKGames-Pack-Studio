#pragma once

#include "core/Types.h"
#include "format/eter/EixIndexParser.h"
#include "format/eter/EterKeys.h"
#include "util/CancelToken.h"

#include <filesystem>
#include <vector>

namespace fkgames::eter {

class EpkDataReader {
public:
    explicit EpkDataReader(EterKeys keys = verifiedType2Keys()) : keys_(keys) {}

    Result<std::vector<std::uint8_t>> readEntry(
        const fs::path& epkPath, const EixRecord& record,
        const CancelToken* cancel = nullptr) const;

private:
    EterKeys keys_;
};

} // namespace fkgames::eter
