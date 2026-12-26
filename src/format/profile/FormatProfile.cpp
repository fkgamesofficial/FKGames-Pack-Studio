#include "format/profile/FormatProfile.h"
#include <fstream>
#include <sstream>
#include <cstring>

namespace fkgames::profile {

bool loadProfile(const std::string& path, FormatProfile& out, std::string& error) {
    std::ifstream in(path);
    if (!in) { error = "profile missing"; return false; }
    std::stringstream buf;
    buf << in.rdbuf();
    const auto s = buf.str();
    auto grab = [&](const char* key) -> std::string {
        auto p = s.find(std::string("\"") + key + "\"");
        if (p == std::string::npos) return {};
        auto q = s.find('"', s.find(':', p) + 1);
        if (q == std::string::npos) return {};
        auto e = s.find('"', q + 1);
        if (e == std::string::npos) return {};
        return s.substr(q + 1, e - q - 1);
    };
    out.id = grab("id");
    out.magic = grab("magic");
    out.tailMagic = grab("tailMagic");
    out.compress = grab("compress");
    out.expectedSignatureAfterDecode = grab("expectedSignatureAfterDecode");
    out.crypto.algo = grab("algo");
    out.crypto.keySource = grab("keySource");
    out.verified = s.find("\"verified\": true") != std::string::npos;
    if (out.id.empty() || out.magic.empty()) { error = "id or magic missing"; return false; }
    if (out.verified && out.crypto.keySource.empty()) {
        error = "verified requires keySource";
        return false;
    }
    return true;
}

bool inspectHeader(const std::string& filePath, const FormatProfile& profile, std::string& report) {
    std::ifstream in(filePath, std::ios::binary);
    if (!in) { report = "file missing"; return false; }
    char magic[4]{};
    in.read(magic, 4);
    if (std::memcmp(magic, profile.magic.data(), 4) != 0) {
        report = "magic mismatch";
        return false;
    }
    report = "magic matches; decode not verified";
    return true;
}

} // namespace fkgames::profile
