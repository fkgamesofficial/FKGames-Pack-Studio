# Örnek dosya analizi

Orijinal dosyalar değiştirilmedi. SHA-256 işlem öncesi kaydedildi.

## root (uzantısız)
- Boyut: 142842
- SHA-256: bc1d4c17135961d3f2f9fe7dd37704f60c5a81a697d19276d79cae9fb754be4e
- İmza: MCOZ
- +4: 3344, +8: 3318, +12: 15564
- Dosya boyutu bu alanlarla tek gövde olarak eşleşmiyor.
- Tek MCOZ imzası. Okunabilir indeks veya dosya adı yok.
- Sonuç: Doğrulanmış paket okuyucusu yazılmadı. Anahtar veya kayıt yapısı eksik.

## root.pak
- Boyut: 1008101
- SHA-256: c5dfbf6e14b01d6e93dbacd7eb83cef4f46d5c734cc1bf94f3095bba774a160b
- İmza: PAK\\0
- +4: 10, +8: 988481, +12: 0, +16: 19620, +20: 377
- Okunabilir dosya adı yok. EPKD ve MCOZ yok.
- Sonuç: Kayıt düzeni ve şifreleme doğrulanmadı. Okuyucu yazılmadı.

## alune_parts_effects.mdp
- Boyut: 61668281
- SHA-256: 3a785fd39c540a17d078f581a2ab9888e135886d41a5ae80c9f1ea24c9457c76
- İmza: MCOZ
- İlk alanda okunabilir model metni: BoundingSphereRadius, Position, Group Particle
- 456 MCOZ imzası
- Sonuç: Model/efekt dosyası. Paket arşivi olarak doğrulanmadı. Okuyucu yazılmadı.

## data02.mdx
- Boyut: 339336
- SHA-256: 3ac9dc1865193e80481a6feb8d4c9b6dee4143207df975e8edbdf898fbfd52b1
- İmza: MDX1 ardından MCOZ
- MDX1 sarmalayıcı. İçerik şifreli/sıkıştırılmış model gibi duruyor.
- Sonuç: Model formatı. Paket okuyucusu yazılmadı.

## Uygulanmayan
- Tek dosyalı root/locale paket okuyucusu: bu örneklerle doğrulanmadı.
- Type 0, 1, 3, 4, 5, 6: örnek yok.
- Metin2 istemci .fkgames okuyucusu: istemci kaynağı yok.
- AES-256-GCM / Argon2id: bu ortamda başlık dosyaları yok, derlenip test edilmedi.
