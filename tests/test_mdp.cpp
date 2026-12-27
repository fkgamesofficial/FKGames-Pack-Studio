#include "format/mdp/MdpReader.h"

#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

static fs::path find(std::initializer_list<const char*> candidates) {
    for (auto c : candidates) {
        fs::path p(c);
        if (fs::exists(p)) return p;
    }
    return {};
}

int main() {
    int failed = 0;

    const auto mdp = find({"/tmp/packs/ruby/data00.mdp", "/workspace/attachments/data00.mdp"});
    if (mdp.empty()) {
        std::cout << "SKIP: data00.mdp fixture not in this environment\n";
    } else {
        fkgames::mdp::MdpReader reader;
        auto entries = reader.read(mdp);
        if (!entries) {
            std::cout << "FAIL mdp: " << entries.error().message << "\n";
            failed++;
        } else {
            const auto& list = entries.value();
            bool ok = list.size() == 55 && list[0].rawSize == 5879 &&
                      list[0].data.size() >= 12 &&
                      std::string(list[0].data.begin(), list[0].data.begin() + 11) == "# AYYILDIZ2";
            std::cout << (ok ? "PASS" : "FAIL") << " mdp 55 blocks, first is AYYILDIZ2 theme text\n";
            if (!ok) failed++;
        }
    }

    const auto mdx = find({"/tmp/packs/ruby/data00.mdx"});
    if (mdx.empty()) {
        std::cout << "SKIP: data00.mdx not in this environment\n";
    } else {
        fkgames::mdp::MdxReader reader;
        auto entries = reader.read(mdx);
        if (!entries) {
            std::cout << "FAIL data00.mdx: " << entries.error().message << "\n";
            failed++;
        } else {
            const auto& list = entries.value();
            bool ok = list.size() == 192 && list[0].offset == 0 && list[0].type == 2;
            std::cout << (ok ? "PASS" : "FAIL") << " data00.mdx EPKD count=" << list.size() << "\n";
            if (!ok) failed++;
        }
    }

    const auto prop = find({"/tmp/packs/ruby/property.mdx"});
    if (prop.empty()) {
        std::cout << "SKIP: property.mdx not in this environment\n";
    } else {
        fkgames::mdp::MdxReader reader;
        auto entries = reader.read(prop);
        if (!entries) {
            std::cout << "FAIL property.mdx: " << entries.error().message << "\n";
            failed++;
        } else {
            const auto& list = entries.value();
            bool ok = list.size() == 2586 && list[0].name == "property/reserve" && list[0].type == 1;
            std::cout << (ok ? "PASS" : "FAIL") << " property.mdx names=" << list.size()
                      << " first=" << (list.empty() ? "" : list[0].name) << "\n";
            if (!ok) failed++;
        }
    }

    return failed ? 1 : 0;
}
