# FKGames Pack Studio v3.0.0 — Nihai Rapor

## Bu sürümde yapılanlar
- POSIX başlıkları (`unistd.h`, `fcntl.h`) `#ifndef _WIN32` ile korundu.
- `FileIo::writeAtomic` gerçek temp + rename yapar.
- Linux çıkarma: `open` + `openat` + `O_NOFOLLOW`.
- Güvenlik testi Windows'ta `temp_directory_path` kullanır.

## Testler (g++ 12.2.0, Linux, CMake yok)
- test_fkgames_security: 13/13 PASS
- test_fkgames: Failed=0
- test_eixepk: 39/39 PASS

## Tamamlanan
- Type 2 EIX/EPK açma, listeleme, çıkarma, oluşturma
- .fkgames v1 açma, listeleme, seçili/tümünü çıkarma, oluşturma
- Linux symlink/TOCTOU koruması

## Eksik / test edilmedi
- Windows Qt 6.12.1 MinGW derlemesi: bu ortamda Qt yok, EXE üretilmedi
- Windows reparse point/junction: test edilmedi
- Akış tabanlı okuma: uygulanmadı. readAll hâlâ belleğe alır. 2 GiB sınır kodda var, test edilmedi
- Tam i18n: tamamlanmadı
- AES-256-GCM, Argon2id: uygulanmadı
- Type 0, 1, 3, 4, 5, 6: uygulanmadı
- Dört Metin2 dosyası (root, root.pak, data00.mdp, data00.mdx): çözülmedi, okuyucu yok

## Windows
Linux testleri Windows testi değildir.
