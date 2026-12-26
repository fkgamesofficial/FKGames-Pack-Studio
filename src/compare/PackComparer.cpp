#include "compare/PackComparer.h"

#include "format/eter/EixEpkReader.h"
#include "format/fkgames/FkGamesReader.h"
#include "util/Hash.h"

#include <map>
#include <unordered_map>

namespace fkgames {

namespace {

bool isValidUtf8(const std::string& s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        std::size_t need = 0;
        if (c < 0x80) {
            ++i;
            continue;
        } else if ((c & 0xE0) == 0xC0) {
            need = 1;
            if (c < 0xC2) return false;
        } else if ((c & 0xF0) == 0xE0) {
            need = 2;
        } else if ((c & 0xF8) == 0xF0) {
            need = 3;
            if (c > 0xF4) return false;
        } else {
            return false;
        }
        if (i + need >= s.size()) return false;
        for (std::size_t k = 1; k <= need; ++k) {
            const unsigned char cc = static_cast<unsigned char>(s[i + k]);
            if ((cc & 0xC0) != 0x80) return false;
        }
        i += need + 1;
    }
    return true;
}

std::string latin1ToUtf8(const std::string& s) {
    std::string out;
    out.reserve(s.size() * 2);
    for (unsigned char c : s) {
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back(static_cast<char>(0xC0 | (c >> 6)));
            out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    return out;
}

// Karşılaştırma anahtarı: geçerli UTF-8 ise olduğu gibi, değilse Latin-1 → UTF-8.
// Böylece orijinal Windows-1254/Latin-1 baytları ile doğru UTF-8 karşılıkları eşleşir.
std::string canonicalName(const std::string& raw) {
    if (isValidUtf8(raw)) return raw;
    return latin1ToUtf8(raw);
}

struct Item {
    std::uint64_t size{0};
    std::string hash;
    std::string rawName;
};

} // namespace

namespace {
bool isFk(const fs::path& p) {
    const auto ext = p.extension().string();
    return ext == ".fkgames" || ext == ".FKGAMES";
}
Result<std::map<std::string, Item>> loadFk(const fs::path& path) {
    FkGamesFormat fmt;
    auto list = fmt.listEntries(path);
    if (!list) return list.error();
    std::map<std::string, Item> out;
    for (const auto& e : list.value()) {
        out[e.virtualPath] = {e.rawSize, e.contentHashHex, e.virtualPath};
    }
    return out;
}
} // namespace

Result<std::vector<PackDiffEntry>> PackComparer::compare(const fs::path& a,
                                                         const fs::path& b) const {
    if (isFk(a) || isFk(b)) {
        if (!isFk(a) || !isFk(b)) {
            return Error{ErrorCode::InvalidArgument,
                         "Karşılaştırma aynı formatta olmalı: ikisi de .fkgames veya ikisi de EIX."};
        }
        auto la = loadFk(a);
        if (!la) return la.error();
        auto lb = loadFk(b);
        if (!lb) return lb.error();
        std::vector<PackDiffEntry> out;
        for (const auto& [name, item] : la.value()) {
            auto it = lb.value().find(name);
            if (it == lb.value().end()) {
                out.push_back({DiffKind::Removed, name, item.size, 0, item.hash, {}});
                continue;
            }
            if (item.hash != it->second.hash) {
                out.push_back({DiffKind::Modified, name, item.size, it->second.size,
                               item.hash, it->second.hash});
            }
        }
        for (const auto& [name, item] : lb.value()) {
            if (!la.value().count(name)) {
                out.push_back({DiffKind::Added, name, 0, item.size, {}, item.hash});
            }
        }
        return out;
    }
    auto epkOf = [](fs::path p) {
        p.replace_extension(".epk");
        return p;
    };
    EixEpkReader left;
    EixEpkReader right;
    if (auto opened = left.open(a, epkOf(a)); !opened) return opened.error();
    if (auto opened = right.open(b, epkOf(b)); !opened) return opened.error();

    std::map<std::string, Item> ma;
    std::map<std::string, Item> mb;
    for (const auto& rec : left.index().records) {
        auto data = left.extractEntry(rec.id);
        if (!data) return data.error();
        ma[canonicalName(rec.name)] = {data.value().size(), Hash::sha256Hex(data.value()), rec.name};
    }
    for (const auto& rec : right.index().records) {
        auto data = right.extractEntry(rec.id);
        if (!data) return data.error();
        mb[canonicalName(rec.name)] = {data.value().size(), Hash::sha256Hex(data.value()), rec.name};
    }

    std::vector<PackDiffEntry> out;
    std::vector<std::string> unmatchedA;
    std::vector<std::string> unmatchedB;

    for (const auto& [key, item] : ma) {
        auto it = mb.find(key);
        if (it == mb.end()) {
            unmatchedA.push_back(key);
            continue;
        }
        if (item.hash != it->second.hash) {
            out.push_back({DiffKind::Modified, item.rawName, item.size, it->second.size,
                           item.hash, it->second.hash});
        }
    }
    for (const auto& [key, item] : mb) {
        if (!ma.count(key)) unmatchedB.push_back(key);
    }

    // İsim kodlaması bozulmuş (ör. U+FFFD) ama içerik aynı olan dosyalar.
    // Yalnızca şu üç koşul sağlanırsa eşleştir:
    //  1) içerik hash'i her iki tarafta da benzersiz,
    //  2) ASCII iskeleti (0x20-0x7E) aynı ve boş değil,
    //  3) böylece File.TXT / file.txt veya tamamen farklı adlar yanlışlıkla eşleşmez.
    auto asciiSkeleton = [](const std::string& s) {
        std::string out;
        for (unsigned char c : s) {
            if (c >= 0x20 && c < 0x7F) out.push_back(static_cast<char>(c));
        }
        return out;
    };
    std::unordered_map<std::string, std::string> hashToKeyA;
    std::unordered_map<std::string, int> hashCountA;
    for (const auto& key : unmatchedA) {
        const auto& h = ma[key].hash;
        hashCountA[h]++;
        hashToKeyA[h] = key;
    }
    std::unordered_map<std::string, std::string> hashToKeyB;
    std::unordered_map<std::string, int> hashCountB;
    for (const auto& key : unmatchedB) {
        const auto& h = mb[key].hash;
        hashCountB[h]++;
        hashToKeyB[h] = key;
    }

    std::map<std::string, bool> matchedA;
    std::map<std::string, bool> matchedB;
    for (const auto& [h, keyA] : hashToKeyA) {
        if (hashCountA[h] != 1) continue;
        auto it = hashToKeyB.find(h);
        if (it == hashToKeyB.end() || hashCountB[h] != 1) continue;
        const auto skA = asciiSkeleton(ma[keyA].rawName);
        const auto skB = asciiSkeleton(mb[it->second].rawName);
        if (skA.empty() || skA != skB) continue;
        matchedA[keyA] = true;
        matchedB[it->second] = true;
    }

    for (const auto& key : unmatchedA) {
        if (matchedA.count(key)) continue;
        const auto& item = ma[key];
        out.push_back({DiffKind::Removed, item.rawName, item.size, 0, item.hash, {}});
    }
    for (const auto& key : unmatchedB) {
        if (matchedB.count(key)) continue;
        const auto& item = mb[key];
        out.push_back({DiffKind::Added, item.rawName, 0, item.size, {}, item.hash});
    }
    return out;
}

} // namespace fkgames
