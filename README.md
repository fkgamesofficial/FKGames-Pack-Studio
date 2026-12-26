# FKGames Pack Studio

Windows masaüstü aracı. Qt 6 Widgets, C++20.

## Doğrulanan
- Type 2 EIX/EPK okuma, yazma, çıkarma, karşılaştırma, toplu işlem.
- `.fkgames` v1 okuma, yazma, çıkarma, karşılaştırma, toplu işlem.
- Türkçe / İngilizce dil değişimi ve kalıcılık.
- Altı tema: FKGames Gaming, Premium Dark, Midnight Purple, Graphite Pro, Professional Light, Futuristic Blue.
- Mevcut proje logosu korunur.

## Tanınan ama açılamayan
- `root` (MCOZ+SZP3): bilinen Type 2 anahtarı açmıyor.
- `root.pak` (PAK): boyut bölünmesi doğrulandı, indeks şifreli.
- `data00.mdp` (MCOZ, 179 blok): bilinen anahtar açmıyor.
- `data00.mdx` (MDX1+MCOZ): MDP eşleşmesi doğrulanmadı.

Bu dört dosya için okuyucu uydurulmadı. Paket Analizi formatı ve engeli yazar.

## Desteklenmeyen
Type 0, 1, 3, 4, 5, 6. AES-256-GCM, Argon2id, HKDF, Zstd. Metin2 istemci `.fkgames` okuyucusu.
