# Güvenlik Kanıtı

Ortam: Linux 6.12.8, g++ 12.2.0. CMake yok. Testler g++ ile çalıştırıldı.

## Linux
- Çıktı klasörü `open(..., O_DIRECTORY|O_NOFOLLOW)` ile açılır.
- Dosya `openat(dirfd, name, O_NOFOLLOW|O_CREAT|O_TRUNC)` ile yazılır.
- Yolun tüm bileşenleri ve çıktı kökünün üst dizinleri symlink için taranır.
- TOCTOU: dizin fd'si üzerinden yazıldığı için son bileşen yarışı kapanır.

## Windows
- Linux çözümü Windows için yeterli kabul edilmedi.
- Windows reparse point/junction bu ortamda test edilmedi.
- Windows QA talimatları docs/WINDOWS_QA.md içinde.

## Testler
| Senaryo | Sonuç |
|---|---|
| offset + size overflow | PASS |
| Dosya sınırı aşımı | PASS |
| Bozuk indeks | PASS |
| Mutlak yol | PASS |
| C:foo.txt | PASS |
| .. geçişi | PASS |
| Doğrudan symlink | PASS (oluşturuldu, reddedildi, dışarı yazılmadı) |
| İç içe üst dizin symlink | PASS (oluşturuldu, reddedildi, dışarı yazılmadı) |
| SHA-256 uyuşmazlığı | PASS |
| 2 GiB dosya | TEST EDİLMEDİ |

## Akış tabanlı okuma
Uygulanmadı. FileIo::readAll hâlâ dosyayı belleğe alır. 2 GiB sınır kodda var, test edilmedi.
