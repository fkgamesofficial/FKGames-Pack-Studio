#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace fkgames::profile {

struct CryptoProfile {
    std::string algo;
    std::string keyEndian;
    std::vector<uint32_t> key;
    std::string keySource;
};

struct FormatProfile {
    std::string id;
    std::string magic;
    int headerSize = 0;
    int dataOffset = 0;
    std::string tailMagic;
    int tailBackOffset = 0;
    CryptoProfile crypto;
    std::string compress;
    std::string expectedSignatureAfterDecode;
    bool verified = false;
};

// Returns false if the file is missing or not valid JSON for this schema.
bool loadProfile(const std::string& path, FormatProfile& out, std::string& error);

// Reads only the header and tail. Does not decrypt. Sets verified=false.
// A profile is solved only when an external decoder later produces the expected signature.
bool inspectHeader(const std::string& filePath, const FormatProfile& profile, std::string& report);

} // namespace fkgames::profile
