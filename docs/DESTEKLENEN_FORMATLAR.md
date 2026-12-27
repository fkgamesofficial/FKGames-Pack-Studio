# Desteklenen formatlar

| Format | Durum | Not |
|---|---|---|
| EIX/EPK Type 2 | Doğrulandı | root.eix / root.epk, 102 kayıt, XTEA + LZO |
| .fkgames v1 | Uygulandı, birim test | Şifresiz, sıkıştırmasız, SHA-256 |
| EIX/EPK Type 0,1,3,4,5,6 | Desteklenmiyor | Bağımsız örnek yok |
| Metin2 istemci .fkgames okuma | Yok | İstemci kaynağı yok |
| AES-256-GCM | Yok | OpenSSL bu ortamda yok, kod uygulanmadı |

## Deneysel

- `.mdp`: içerik çıkarma doğrulandı (Type 2 veri anahtarı + XTEA + LZO). Dosya adları yok. Ayrıntı: docs/MDP_FORMAT.md
- `data00.mdx`, uzantısız `root`, `root.pak`: çözülmedi.
