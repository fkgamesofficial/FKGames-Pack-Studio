# Tehdit modeli — gerçek durum

## Var
- Kaynak EIX/EPK üzerine yazılmaz.
- SHA-256 içerik özeti hesaplanır.
- Çıktı geçici dosya ve `.bak` ile yayımlanır.
- Onay alınmadan yıkıcı işlem başlatılmaz.

## Yok
- AES-256-GCM uygulanmadı.
- Argon2id uygulanmadı.
- HKDF uygulanmadı.
- Mutlak güvenlik iddiası yoktur.
- `.fkgames` dosyası Metin2 istemcisi tarafından okunmaz.
