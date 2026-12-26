# FKGames Pack Studio

Windows masaüstü aracı. Qt 6 Widgets, C++20, CMake.

## Doğrulanan (Linux, g++ 12.2.0)

- Type 2 EIX/EPK açma, listeleme, çıkarma, oluşturma
- .fkgames v1 açma, listeleme, seçili/tümünü çıkarma, oluşturma
- Linux symlink/TOCTOU: open + openat + O_NOFOLLOW
- Windows yazma kodu: MoveFileExW (REPLACE_EXISTING). Linux'ta derlenmez, Windows'ta test edilmedi

## Desteklenmeyen

- AES-256-GCM, Argon2id, Zstd
- Type 0, 1, 3, 4, 5, 6
- .anka2, .x2, .y
- Metin2 istemci .fkgames okuyucusu
- root, root.pak, data00.mdp, data00.mdx (anahtar yok)

## Derleme

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Windows: Qt 6.12.1 + MinGW 64-bit. Bu ortamda Qt yok, Windows EXE üretilmedi.

## Test

Linux: test_fkgames_security 13/13, test_fkgames Failed=0, test_eixepk 39/39.
Windows testleri yapılmadı.
