# Aşama 2 — Pack Analysis (salt okunur)

## Çalışan özellikler
- SHA-256 (bellek + dosya akışı)
- Dosya boyutu, varlık, okunabilirlik
- Başlık / kuyruk baytları, hex döküm (parçalı, offset)
- Bilinen imza taraması (heuristik; EPKD vb. kesin format kanıtı değil)
- EIX+EPK çift analizi (stem isimlendirme ipucu)
- TXT / JSON rapor (tahminler etiketli)
- IPackFormat probe: Unverified / NotApplicable (Verified yok)
- Profil bazlı AnalysisHistory
- Kaynak dosyaya yazma yok (test: hash öncesi=sonrası)

## Uygulanmayan (bilinçli)
- EIX/EPK indeks parse, extract, decrypt, repack
- .fkgames writer/reader
- AES / Argon2 / zstd

## Testler
`fkgames_tests` — 37 PASS / 0 FAIL (çekirdek, Qt gerekmez)

```bash
cmake -S . -B build -DFKGAMES_BUILD_UI=OFF -DFKGAMES_BUILD_TESTS=ON
cmake --build build
./build/fkgames_tests
```

UI: `-DFKGAMES_BUILD_UI=ON` + Qt6.

## Gerçek EIX/EPK için sonraki veri ihtiyacı
- En az bir `name.eix` + `name.epk` çifti
- Bilinen içerik listesi veya client type (0/1/2/…) bilgisi
- Varsa XTEA anahtarları / özel type notları
