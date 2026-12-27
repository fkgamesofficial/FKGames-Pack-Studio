#include "security/Nonce.h"

#include "security/CryptoApi.h"

namespace fkgames {

Result<std::vector<std::uint8_t>> Nonce::generate(std::size_t size) const {
#if !defined(FKGAMES_HAS_OPENSSL)
    (void)size;
    return Error::notImplemented("Nonce::generate (OpenSSL RAND_bytes yok)", 6);
#else
    if (size == 0 || size > 1024)
        return Error{ErrorCode::InvalidArgument, "Nonce boyutu 1-1024 bayt olmalı."};
    std::vector<std::uint8_t> out(size);
    if (RAND_bytes(out.data(), static_cast<int>(size)) != 1)
        return Error{ErrorCode::CryptoError, "CSPRNG nonce üretilemedi."};
    return out;
#endif
}

} // namespace fkgames
