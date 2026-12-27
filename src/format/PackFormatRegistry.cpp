#include "format/PackFormatRegistry.h"

#include "format/eter/EixEpkReader.h"
#include "format/fkgames/FkGamesReader.h"
#include "format/mdp/MdpMdxFormat.h"
#include "util/Logger.h"
#include "util/Language.h"

namespace fkgames {

PackFormatRegistry& PackFormatRegistry::instance() {
    static PackFormatRegistry reg;
    return reg;
}

void PackFormatRegistry::registerFormat(std::shared_ptr<IPackFormat> format) {
    if (!format) {
        return;
    }
    Logger::info((isEnglishCore() ? std::string("Format registered: ") : std::string("Format kaydı: ")) + format->name());
    formats_.push_back(std::move(format));
}

std::shared_ptr<IPackFormat> PackFormatRegistry::findForPath(
    const fs::path& path) const {
    for (const auto& f : formats_) {
        if (f->canHandle(path)) {
            return f;
        }
    }
    return nullptr;
}

const std::vector<std::shared_ptr<IPackFormat>>& PackFormatRegistry::all()
    const {
    return formats_;
}

void PackFormatRegistry::registerBuiltins() {
    formats_.clear();
    // Reader sınıfları IPackFormat'ı da uygular (iskelet)
    registerFormat(std::make_shared<EixEpkFormat>());
    registerFormat(std::make_shared<FkGamesFormat>());
    registerFormat(std::make_shared<MdpMdxFormat>());
}

} // namespace fkgames
