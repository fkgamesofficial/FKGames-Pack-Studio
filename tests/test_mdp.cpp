#include "format/mdp/MdpReader.h"

#include "format/eter/Lzo1x.h"
#include "format/eter/Xtea.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

void appendU32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    out.push_back(static_cast<std::uint8_t>(value));
    out.push_back(static_cast<std::uint8_t>(value >> 8));
    out.push_back(static_cast<std::uint8_t>(value >> 16));
    out.push_back(static_cast<std::uint8_t>(value >> 24));
}

void appendEncryptedRecord(std::vector<std::uint8_t>& file,
                           const std::vector<std::uint8_t>& plain) {
    auto compressed = fkgames::eter::lzo1xCompress(plain.data(), plain.size());
    if (!compressed) return;

    std::vector<std::uint8_t> body{'M', 'C', 'O', 'Z'};
    body.insert(body.end(), compressed.value().begin(), compressed.value().end());
    while (body.size() % 8 != 0) body.push_back(0);

    const auto keys = fkgames::eter::verifiedType2Keys();
    const auto encrypted = fkgames::eter::xteaEncrypt(
        body.data(), body.size(), keys.dataKey);

    file.insert(file.end(), {'M', 'C', 'O', 'Z'});
    appendU32(file, static_cast<std::uint32_t>(encrypted.size()));
    appendU32(file, static_cast<std::uint32_t>(compressed.value().size()));
    appendU32(file, static_cast<std::uint32_t>(plain.size()));
    file.insert(file.end(), encrypted.begin(), encrypted.end());
}

void appendPlainRecord(std::vector<std::uint8_t>& file,
                       const std::vector<std::uint8_t>& plain) {
    auto compressed = fkgames::eter::lzo1xCompress(plain.data(), plain.size());
    if (!compressed) return;

    file.insert(file.end(), {'M', 'C', 'O', 'Z'});
    appendU32(file, 0);
    appendU32(file, static_cast<std::uint32_t>(compressed.value().size()));
    appendU32(file, static_cast<std::uint32_t>(plain.size()));
    file.insert(file.end(), {'M', 'C', 'O', 'Z'});
    file.insert(file.end(), compressed.value().begin(), compressed.value().end());
}

bool testSyntheticRecords() {
    const std::string encryptedText =
        "# synthetic encrypted data00 record\n" + std::string(320, 'A');
    const std::string plainText =
        "YPRT\nbuildingfile\t\t\"d:/ymir work/test.gr2\"\n";

    const std::vector<std::uint8_t> encryptedPlain(
        encryptedText.begin(), encryptedText.end());
    const std::vector<std::uint8_t> plainRecord(
        plainText.begin(), plainText.end());

    std::vector<std::uint8_t> bytes;
    appendEncryptedRecord(bytes, encryptedPlain);
    appendPlainRecord(bytes, plainRecord);

    const auto path = std::filesystem::temp_directory_path() /
                      "fkgames_mdp_reader_test.mdp";
    {
        std::ofstream out(path, std::ios::binary);
        if (!out) return false;
        out.write(reinterpret_cast<const char*>(bytes.data()),
                  static_cast<std::streamsize>(bytes.size()));
    }

    fkgames::mdp::MdpReader reader;
    const auto result = reader.read(path);
    std::error_code ec;
    std::filesystem::remove(path, ec);

    if (!result || result.value().size() != 2) return false;
    return result.value()[0].data == encryptedPlain &&
           result.value()[1].data == plainRecord &&
           result.value()[0].rawSize == encryptedPlain.size() &&
           result.value()[1].rawSize == plainRecord.size();
}

bool testRealData00Fixture() {
    const std::filesystem::path sample = "/workspace/attachments/data00.mdp";
    if (!std::filesystem::exists(sample)) {
        std::cout << "SKIP: data00.mdp fixture not in this environment\n";
        return true;
    }

    fkgames::mdp::MdpReader reader;
    auto entries = reader.read(sample);
    if (!entries) {
        std::cout << "FAIL: " << entries.error().message << "\n";
        return false;
    }

    const auto& list = entries.value();
    const bool ok = list.size() == 55 && list[0].rawSize == 5879 &&
                    list[0].data.size() >= 12 &&
                    std::string(list[0].data.begin(), list[0].data.begin() + 11) ==
                        "# AYYILDIZ2";
    std::cout << (ok ? "PASS" : "FAIL")
              << " real data00.mdp: 55 blocks, first is AYYILDIZ2 theme text\n";
    return ok;
}

} // namespace

int main() {
    const bool syntheticOk = testSyntheticRecords();
    std::cout << (syntheticOk ? "PASS" : "FAIL")
              << " synthetic encrypted/plain MDP records\n";
    const bool realOk = testRealData00Fixture();
    return syntheticOk && realOk ? 0 : 1;
}
