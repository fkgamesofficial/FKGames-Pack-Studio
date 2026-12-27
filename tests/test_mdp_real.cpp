#include "format/mdp/MdpReader.h"
#include "format/mdp/MdpMdxFormat.h"

#include <iostream>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

int main() {
    int failed = 0;
    const fs::path ruby = "/tmp/ruby_test";
    if (!fs::exists(ruby / "property.mdx")) {
        std::cout << "SKIP: real ruby files not present\n";
        return 0;
    }

    // Verify exact counts from real files
    fkgames::mdp::MdxReader mdx;
    auto prop = mdx.read(ruby / "property.mdx");
    if (!prop || prop.value().size() != 2586) {
        std::cout << "FAIL property.mdx count expected 2586 got "
                  << (prop ? std::to_string(prop.value().size()) : prop.error().message) << "\n";
        failed++;
    } else {
        std::cout << "PASS property.mdx real count=2586 first=" << prop.value()[0].name << "\n";
    }

    auto d00 = mdx.read(ruby / "data00.mdx");
    if (!d00 || d00.value().size() != 192) {
        std::cout << "FAIL data00.mdx count\n";
        failed++;
    } else {
        std::cout << "PASS data00.mdx real count=192\n";
    }

    // Format integration: list via IPackFormat
    fkgames::MdpMdxFormat fmt;
    auto listed = fmt.listEntries(ruby / "data00.mdx");
    if (!listed || listed.value().size() != 192) {
        std::cout << "FAIL format listEntries\n";
        failed++;
    } else {
        std::cout << "PASS MdpMdxFormat listEntries=" << listed.value().size() << "\n";
    }

    // Extract Type 2 only
    fs::path out = "/tmp/ruby_extract_test";
    fs::remove_all(out);
    auto ext = fmt.extractAll(ruby / "data00.mdx", out);
    if (!ext) {
        std::cout << "FAIL extract: " << ext.error().message << "\n";
        failed++;
    } else {
        // Count extracted files
        int n = 0;
        for (auto& p : fs::recursive_directory_iterator(out))
            if (p.is_regular_file()) ++n;
        std::cout << (n > 0 ? "PASS" : "FAIL") << " extracted Type 2 files=" << n << "\n";
        if (n == 0) failed++;
    }

    return failed ? 1 : 0;
}
