# FKGames Pack Studio

**Sürüm:** 0.2.0 — **Aşama 2: Salt okunur Pack Analysis**

Profesyonel Metin2 pack yönetim, şifreleme ve dönüştürme yazılımı (Windows 10/11 x64).

## Aşama 2'de ne var?

- Pack Analysis modülü (boyut, SHA-256, magic/imza, hex, çift dosya)
- Pack Analysis UI sayfası (TXT/JSON rapor)
- `IPackFormat` probe API (Unverified; uydurma parser yok)
- Multi-Files Profile + analiz geçmişi ayrımı
- 37 otomatik test (kaynak dosya hash değişmez)

## Hâlâ yok (bilinçli)

- EIX/EPK extract / listeleme / decrypt
- `.fkgames` üretimi
- AES / Argon2 / zstd

## Derleme

```bash
# Çekirdek + testler (Qt gerekmez)
cmake -S . -B build -DFKGAMES_BUILD_UI=OFF -DFKGAMES_BUILD_TESTS=ON
cmake --build build
./build/fkgames_tests

# Tam UI (Qt 6 gerekir)
cmake -S . -B build -DFKGAMES_BUILD_UI=ON -DCMAKE_PREFIX_PATH="C:/Qt/6.x/msvc2022_64"
cmake --build build --config Release
```

Ayrıntı: `docs/STAGE2.md`
