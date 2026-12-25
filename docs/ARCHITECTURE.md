# Mimari — gerçek durum

FKGames Pack Studio Qt 6 Widgets, C++20 ve CMake kullanır.

## Çalışan
- Type 2 EIX/EPK okuma ve yazma.
- `.fkgames` v1 yazma ve okuma. Şifreleme yok. Metin2 istemcisi okumaz.
- Profil kalıcılığı: `%LOCALAPPDATA%\FKGamesPackStudio\profiles.json`.
- SHA-256 hesaplama.
- Salt okunur analiz, karşılaştırma, toplu çıkarma.

## Uygulanmayan
- AES-256-GCM, Argon2id, HKDF.
- zstd.
- Type 0, 1, 3, 4, 5, 6.
- Metin2 istemci okuyucusu.
- Windows Release EXE bu kaynak ağacında üretilmedi.

Uzantıdan bağımsız Type 2 açma: MCOZ imzası ve eş dosya aranır. Okuyucu doğrulayamazsa paket açılmaz.
