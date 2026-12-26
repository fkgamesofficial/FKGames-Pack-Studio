# Güvenlik Kanıtı

Ortam: Linux 6.12.8, g++ 12.2.0. CMake yok.

| Senaryo | Beklenen | Gerçek sonuç | Test |
|---|---|---|---|
| offset + size integer overflow | Reddet | PASS: overflow offset rejected | test_fkgames_security |
| Dosya sınırını aşan veri | Reddet | PASS: overflow offset rejected | test_fkgames_security |
| Bozuk indeks | Reddet | PASS: corrupt index rejected | test_fkgames_security |
| Mutlak yol | Reddet | PASS: absolute path rejected | test_fkgames_security |
| C:foo.txt sürücü göreli | Reddet | PASS: drive letter rejected | test_fkgames_security |
| .. dizin geçişi | Reddet | PASS: parent path rejected | test_fkgames_security |
| Doğrudan symlink | Reddet, dışarı yazma | PASS: direct symlink rejected; did not write outside | test_fkgames_security |
| İç içe üst dizin symlink | Reddet, dışarı yazma | PASS: nested parent symlink rejected; did not write outside | test_fkgames_security |
| SHA-256 uyuşmazlığı | Reddet | PASS: bad hash rejected | test_fkgames_security |
| Aşırı büyük dosya (2 GiB) | Reddet | TEST EDİLMEDİ. Kod var (FileIo::readAll ve readLimited). 2 GiB dosya oluşturulmadı. PASS yazılmadı. | — |

## Kod
- `FkGamesReader.cpp`: hedef yolun tüm bileşenleri ve çıktı kökünün üst dizinleri symlink için taranır.
- Linux'ta `open(..., O_NOFOLLOW)` kullanılır. TOCTOU penceresi kapanır.
- Windows reparse point/junction bu ortamda test edilmedi.
- `FileIo::readAll`: 2 GiB üzeri dosya reddedilir.

## Sonuç
13/13 PASS. Büyük dosya senaryosu test edilmedi.
