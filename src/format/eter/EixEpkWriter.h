#pragma once

#include "core/Types.h"
#include "util/CancelToken.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace fkgames {

namespace fs = std::filesystem;

struct EterPackFile {
    std::uint32_t id{0xFFFFFFFFu};
    std::string name;
    std::vector<std::uint8_t> data;
};

struct EterPackEdit {
    enum class Action { Add, Remove, Replace };
    Action action{Action::Add};
    std::string name;
    std::vector<std::uint8_t> data;
};

class EixEpkWriter {
public:
    Result<bool> write(const fs::path& sourceDir, const fs::path& eixOut,
                       const fs::path& epkOut, const PackWriteOptions& options);

    Result<bool> writeFiles(const std::vector<EterPackFile>& files,
                            const fs::path& eixOut, const fs::path& epkOut,
                            const PackWriteOptions& options,
                            CancelToken* cancel = nullptr);

    Result<bool> repack(const fs::path& eixIn, const fs::path& epkIn,
                        const std::vector<EterPackEdit>& edits,
                        const fs::path& eixOut, const fs::path& epkOut,
                        const PackWriteOptions& options,
                        CancelToken* cancel = nullptr);
};

} // namespace fkgames
