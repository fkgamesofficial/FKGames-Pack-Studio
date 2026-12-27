# Çözülemeyen Metin2 Formatları – Araştırma Kaydı (d767463 sonrası)

Tarih: 2026-12-27  
Ortam: Linux sandbox (python3, g++, objdump, strings, cryptography, lzo)  
Orijinal dosyalar değiştirilmedi; yalnızca kopyalar analiz edildi.

## Ruby Type 1 MDP (enc_len=0)

- Gerçek örnek: data00.mdp offset 3080
- Header: MCOZ, +4=0, +8=769 (comp?), +12=2002 (raw)
- Payload: başka bir MCOZ ile başlıyor, ardından kısmen okunabilir metin (`CHAT_RGB_TALK = (255, ...`)
- Denenenler:
  - LZO1X (farklı offset ve beklenen boyutlarla) → başarısız
  - zlib → başarısız
- Sonuç: **ÇÖZÜLEMEDİ**. Type 2’den farklı bir işlem gerekiyor. Anahtar veya özel algoritma kanıtı yok. Desteklenmiyor.

## Emperia2 – uzantısız root

- Boyut: 142842
- Başlık: MCOZ, +4=3344, +8=3318, +12=15564
- 16 + 3344 = 3360; SZP3 imzası 3364’te
- SZP3 sonrası “root” ve ek alanlar; dosya sonunda SZP3TAIL mevcut
- serverdefense.key (16 bayt): `68ed0e39b963479b756293fb9d333850`
- Denenenler:
  - AES-ECB / AES-CBC (zero IV) ile serverdefense.key ve sıfır/FF anahtarlar → tanınabilir plaintext yok
- Emperia2.exe içinde LZO ve zstd string’leri var, ancak SZP3 işleme kodu ve anahtar kaynağı statik olarak çıkarılamadı.
- Sonuç: **ÇÖZÜLEMEDİ**. Eksik: doğru şifreleme anahtarı / türetme ve SZP3 payload işleme sırası.

## Battle2 – root.pak

- Boyut: 1008101
- Başlık: `PAK\0`, +4=10, +8=988481, +12=0, +16=19620
- Erken ofsetlerden itibaren yüksek entropi (şifreli indeks/veri ile uyumlu)
- battle2.bin içinde:
  - `LZObject: key incorrect`
  - `LZObject: Decompress failed(decrypt)`
  - `Decryption failed - MAC verification error` (AES-GCM veya benzeri MAC’li şifrelemeyi işaret ediyor)
  - LZO string’leri
- Statik aramada tekrar eden yüksek entropili 16-baytlık anahtar adayı bulunamadı (çoğu x64 kod prologu).
- Sonuç: **ÇÖZÜLEMEDİ**. Eksik: AES anahtarı (veya türetme), mod, IV/nonce ve indeks çözümleme.

## Korunan çalışan özellikler

- EIX/EPK Type 2
- Ruby MDP/MDX Type 2 (2586 / 192 kayıt doğrulandı, orphan dahil)
- .fkgames v1

Bu formatlar için sahte okuyucu veya destek iddiası eklenmedi.

## Ek Araştırma (Master Directive sonrası)

### Kaynaklar
- Metin2Dev Crypted Object / EterPack dokümantasyonu: Type 1 = LZO (XTEA yok), Type 2 = LZO+XTEA.
- Metin2 Archives Manager ve 42pak-generator gibi araçlar standart EterPack ve yeni VPK formatlarını hedefliyor; özel SZP3 veya PAK\0 v10 için kanıt bulunamadı.
- Client key extraction yöntemleri (DevILL.dll / EterWizard) runtime gerektiriyor; bu ortamda uygulanamaz.

### Type 1 Ek Testler
- Saf LZO1X denemeleri (skip 0/4/8/12/16, beklenen boyutlar 500–2002) → 0 başarılı.
- Payload "MCOZ" ile başlıyor; standart Type 1 LZO akışıyla uyumsuz.
- Sonuç değişmedi: **ÇÖZÜLEMEDİ**.

### Emperia2
- EXE içinde ZSTD hata string’leri mevcut (önceki LZO’ya ek).
- SZP3 yapısı doğrulandı ancak doğru anahtar/türetme ve zstd/LZO sırası bulunamadı.
- **ÇÖZÜLEMEDİ**.

### Battle2
- MAC verification error string’i doğrulandı.
- Standart AES-GCM varsayımı hâlâ kanıtlanmadı; anahtar kaynağı yok.
- **ÇÖZÜLEMEDİ**.

### Ortam Sınırları
- Mevcut araçlar: python3 (lzo, cryptography, zlib), g++, objdump, strings.
- Eksik: Ghidra/IDA, Windows runtime, 7z/binwalk, snappy/lz4 kütüphaneleri, client çalıştırma imkânı.
- Windows x64 Release derlemesi bu Linux ortamında yapılamaz.
