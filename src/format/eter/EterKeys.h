#pragma once

#include <array>
#include <cstdint>

namespace fkgames::eter {

/// Doğrulanmış type-2 varsayılan anahtarlar.
/// Tek kaynak: PackMakerLite.json ile EXE içindeki ardışık DWORD'ler.
/// EncryptionManager / KeyStore bu anahtarları tutmaz.
struct EterKeys {
    std::array<std::uint32_t, 4> indexKey{
        45129401u, 92367215u, 681285731u, 1710201u};
    std::array<std::uint32_t, 4> dataKey{
        78952482u, 527348324u, 1632942u, 486274726u};
};

inline EterKeys verifiedType2Keys() { return EterKeys{}; }

} // namespace fkgames::eter
