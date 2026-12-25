# Nihai rapor

## Tamamlanan
- Type 2 EIX/EPK okuma, çıkarma, oluşturma, düzenleme (önceki sürüm korundu).
- Türkçe ad: orijinal `0xDD` → `İ`, Windows çıkarma doğrulandı.
- `.fkgames` v1 yazma/okuma, SHA-256, bozuk paket reddi.
- EIX/EPK Type 2 → `.fkgames` dönüştürme sayfası.
- Açılış ekranı.
- Discord düğmesi kullanıcı adını kopyalar; sahte URL yok.

## Test
- fkgames: 5/5 PASS (yazma, liste, çıkarma, Unicode ad, bozukluk).
- unpack flow: 64/64 PASS.
- Qt 6.12.1 MinGW derlemesi bu ortamda yapılmadı.

## Doğrulanmayan
- Type 0, 1, 3, 4, 5, 6.
- PackMakerLite ile yeni paket uyumu.
- AES-256-GCM.
- Metin2 istemcisinin `.fkgames` okuması.

## Windows EXE
Üretilmedi. Qt bu ortamda yok. `docs/WINDOWS_KURULUM.md` adımlarını kullanın.
