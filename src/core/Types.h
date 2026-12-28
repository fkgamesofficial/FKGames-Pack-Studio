#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace fkgames {

/// Uygulama sürümü (CMake tanımlarından)
inline constexpr int kVersionMajor = FKGAMES_VERSION_MAJOR;
inline constexpr int kVersionMinor = FKGAMES_VERSION_MINOR;
inline constexpr int kVersionPatch = FKGAMES_VERSION_PATCH;

enum class ErrorCode {
    Ok = 0,
    NotImplemented,      ///< Özellik henüz Aşama X'te; sahte başarı yok
    InvalidArgument,
    IoError,
    FormatUnsupported,   ///< Bilinmeyen / doğrulanmamış pack varyasyonu
    Unauthorized,        ///< License required
    FormatCorrupt,
    CryptoError,
    Cancelled,
    Internal
};

struct Error {
    ErrorCode code{ErrorCode::Internal};
    std::string message;

    static Error notImplemented(std::string_view feature, int stage) {
        Error e;
        e.code = ErrorCode::NotImplemented;
        e.message = std::string(feature) + " henüz uygulanmadı (Aşama " +
                    std::to_string(stage) + ").";
        return e;
    }
};

template <typename T>
class Result {
public:
    Result(T value) : data_(std::move(value)) {}
    Result(Error err) : data_(std::move(err)) {}

    bool ok() const { return std::holds_alternative<T>(data_); }
    explicit operator bool() const { return ok(); }

    const T& value() const { return std::get<T>(data_); }
    T& value() { return std::get<T>(data_); }
    const Error& error() const { return std::get<Error>(data_); }

private:
    std::variant<T, Error> data_;
};

/// Pack girişinin soyut temsili (format bağımsız)
struct PackEntryInfo {
    std::string virtualPath;   ///< Oyun içi yol
    std::uint64_t rawSize{0};
    std::uint64_t storedSize{0};
    std::uint32_t flags{0};
    std::string contentHashHex; ///< Boş olabilir (henüz hesaplanmadı)
};

enum class PackKind {
    Unknown,
    EterPack,   ///< .eix + .epk
    FkGames,    ///< .fkgames
};

struct PackOpenOptions {
    bool readOnly{true};
};

struct PackWriteOptions {
    bool encrypt{true};           ///< Varsayılan: şifreleme AÇIK
    int compressionLevel{3};      ///< zstd benzeri seviye (ileride)
    std::string password;         ///< KeyStore / türetim için (düz metin anahtar değil)
};

} // namespace fkgames
