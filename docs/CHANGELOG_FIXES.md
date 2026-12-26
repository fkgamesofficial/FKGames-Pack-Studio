# Değişiklik Kanıtı

## src/format/fkgames/FkGamesReader.cpp
- Tüm yol bileşenleri ve çıktı kökünün üst dizinleri symlink için taranır.
- Linux'ta `open(..., O_NOFOLLOW)` ile yazılır.
- Test: test_fkgames_security 13/13 PASS.

## src/util/FileIo.cpp
- `readAll` 2 GiB üzeri dosyayı reddeder.
- 2 GiB dosya testi yapılmadı.

## tests/test_fkgames_security.cpp
- Doğrudan ve iç içe üst dizin symlink testleri eklendi.
- Symlink oluşturulamazsa SKIP yazılır, PASS sayılmaz.

## docs/*
- Raporlar gerçek 13/13 çıktısıyla eşitlendi.
