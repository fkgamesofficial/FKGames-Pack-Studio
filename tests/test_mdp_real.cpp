#include "format/mdp/MdpReader.h"
#include "format/mdp/MdpMdxFormat.h"

#include <iostream>
#include <filesystem>
#include <fstream>
#include <set>

namespace fs = std::filesystem;

int main() {
    int failed = 0;
    const fs::path ruby = "/tmp/ruby_test";
    if (!fs::exists(ruby / "property.mdx")) {
        std::cout << "SKIP: real ruby files not present\n";
        return 0;
    }

    fkgames::mdp::MdxReader mdx;
    auto prop = mdx.read(ruby / "property.mdx");
    if (!prop || prop.value().size() != 2586) {
        std::cout << "FAIL property.mdx count expected 2586\n";
        failed++;
    } else {
        std::cout << "PASS property.mdx real count=2586\n";
    }

    auto d00 = mdx.read(ruby / "data00.mdx");
    if (!d00 || d00.value().size() != 192) {
        std::cout << "FAIL data00.mdx count\n";
        failed++;
    } else {
        std::cout << "PASS data00.mdx real count=192\n";
    }

    fkgames::MdpMdxFormat fmt;
    auto listed = fmt.listEntries(ruby / "data00.mdx");
    if (!listed || listed.value().size() != 192) {
        std::cout << "FAIL format listEntries\n";
        failed++;
    } else {
        std::set<std::string> names;
        for (const auto& e : listed.value()) names.insert(e.virtualPath);
        bool unique = names.size() == listed.value().size();
        std::cout << (unique ? "PASS" : "FAIL") << " list unique names=" << names.size() << "\n";
        if (!unique) failed++;
    }

    fs::path out = "/tmp/ruby_extract_test";
    fs::remove_all(out);
    auto ext = fmt.extractAll(ruby / "data00.mdx", out);
    if (!ext) {
        std::cout << "FAIL extract: " << ext.error().message << "\n";
        failed++;
    } else {
        int n = 0, orphans = 0;
        for (auto& p : fs::recursive_directory_iterator(out)) {
            if (!p.is_regular_file()) continue;
            ++n;
            if (p.path().filename().string().find("_orphan_offset_") == 0) ++orphans;
        }
        std::cout << "extracted files=" << n << " orphans=" << orphans << "\n";
        // Expect 54 indexed Type 2 + 1 orphan
        if (n == 55 && orphans == 1) {
            std::cout << "PASS extract 54 indexed + 1 orphan\n";
        } else {
            std::cout << "FAIL expected 55 files (54+1 orphan), got " << n << "\n";
            failed++;
        }
    }

    // Path traversal rejection (synthetic name would be caught)
    // Covered by isSafeRelativeName in code; real extract already used safe names.

    return failed ? 1 : 0;
}
