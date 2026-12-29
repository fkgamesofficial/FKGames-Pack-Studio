# Desteklenen formatlar

| Format | Durum | Not |
|---|---|---|
| EIX/EPK Type 2 | Doğrulandı | root.eix / root.epk, 102 kayıt, XTEA + LZO |
| .fkgames v1 | Uygulandı, birim test | Şifresiz, sıkıştırmasız, SHA-256 |
| EIX/EPK Type 0,1,3,4,5,6 | Desteklenmiyor | Bağımsız örnek yok |
| Metin2 istemci .fkgames okuma | Yok | İstemci kaynağı yok |
| AES-256-GCM | Yok | Bu özellik uygulama formatına henüz bağlanmadı |

## Deneysel / kısmi inceleme

- `.mdp` tür 2: içerik çıkarma doğrulandı (Type 2 veri anahtarı + XTEA + LZO).
- `.mdx`: Ruby indeks anahtarıyla açıldı (`EPKD` v2, dosya adları ve ofsetler). `property.mdx` 2586 ad, `data00.mdx` 192 kayıt.
- `.mdp` tür 1: henüz açılmıyor.
- Emperia2 uzantısız `root` ve Battle2 `root.pak`: yapı görüldü, içerik açılmadı. Ayrıntı: docs/MDP_FORMAT.md
