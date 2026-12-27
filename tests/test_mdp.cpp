#include "format/mdp/MdpReader.h"

#include <iostream>
#include <filesystem>

int main() {
    const std::filesystem::path sample = "/workspace/attachments/data00.mdp";
    if (!std::filesystem::exists(sample)) {
        std::cout << "SKIP: data00.mdp fixture not in this environment\n";
        return 0;
    }
    fkgames::mdp::MdpReader reader;
    auto entries = reader.read(sample);
    if (!entries) {
        std::cout << "FAIL: " << entries.error().message << "\n";
        return 1;
    }
    const auto& list = entries.value();
    std::cout << "blocks " << list.size() << "\n";
    bool ok = list.size() == 55 && list[0].rawSize == 5879 &&
              list[0].data.size() >= 12 &&
              std::string(list[0].data.begin(), list[0].data.begin() + 11) == "# AYYILDIZ2";
    std::cout << (ok ? "PASS" : "FAIL") << " mdp 55 blocks, first is AYYILDIZ2 theme text\n";
    return ok ? 0 : 1;
}
