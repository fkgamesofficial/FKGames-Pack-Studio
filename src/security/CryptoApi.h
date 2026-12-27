#pragma once

// Minimal declarations for the system libraries. Headers are not installed
// in this environment; the symbols are linked from libcrypto, libargon2, libzstd.

#include <cstddef>
#include <cstdint>

extern "C" {

#if defined(FKGAMES_HAS_OPENSSL)
struct EVP_CIPHER_CTX;
struct EVP_CIPHER;
struct EVP_MD;
struct ENGINE;

EVP_CIPHER_CTX* EVP_CIPHER_CTX_new(void);
void EVP_CIPHER_CTX_free(EVP_CIPHER_CTX* ctx);
const EVP_CIPHER* EVP_aes_256_gcm(void);
const EVP_MD* EVP_sha256(void);
int EVP_EncryptInit_ex(EVP_CIPHER_CTX* ctx, const EVP_CIPHER* type, ENGINE* impl,
                       const unsigned char* key, const unsigned char* iv);
int EVP_EncryptUpdate(EVP_CIPHER_CTX* ctx, unsigned char* out, int* outl,
                      const unsigned char* in, int inl);
int EVP_EncryptFinal_ex(EVP_CIPHER_CTX* ctx, unsigned char* out, int* outl);
int EVP_DecryptInit_ex(EVP_CIPHER_CTX* ctx, const EVP_CIPHER* type, ENGINE* impl,
                       const unsigned char* key, const unsigned char* iv);
int EVP_DecryptUpdate(EVP_CIPHER_CTX* ctx, unsigned char* out, int* outl,
                      const unsigned char* in, int inl);
int EVP_DecryptFinal_ex(EVP_CIPHER_CTX* ctx, unsigned char* out, int* outl);
int EVP_CIPHER_CTX_ctrl(EVP_CIPHER_CTX* ctx, int type, int arg, void* ptr);
int RAND_bytes(unsigned char* buf, int num);
unsigned char* HMAC(const EVP_MD* evp_md, const void* key, int key_len,
                    const unsigned char* d, std::size_t n, unsigned char* md,
                    unsigned int* md_len);
#endif

#if defined(FKGAMES_HAS_ARGON2)
int argon2id_hash_raw(const std::uint32_t t_cost, const std::uint32_t m_cost,
                      const std::uint32_t parallelism, const void* pwd,
                      const std::size_t pwdlen, const void* salt,
                      const std::size_t saltlen, void* hash,
                      const std::size_t hashlen);
#endif

#if defined(FKGAMES_HAS_ZSTD)
std::size_t ZSTD_compress(void* dst, std::size_t dstCapacity, const void* src,
                          std::size_t srcSize, int compressionLevel);
std::size_t ZSTD_decompress(void* dst, std::size_t dstCapacity, const void* src,
                            std::size_t compressedSize);
unsigned long long ZSTD_getFrameContentSize(const void* src, std::size_t srcSize);
unsigned ZSTD_isError(std::size_t code);
const char* ZSTD_getErrorName(std::size_t code);
std::size_t ZSTD_compressBound(std::size_t srcSize);
#endif

}
