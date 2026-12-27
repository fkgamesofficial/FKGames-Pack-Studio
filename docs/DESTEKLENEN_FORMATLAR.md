# Desteklenen formatlar

| Format | Durum | Not |
|---|---|---|
| EIX/EPK Type 2 | Doğrulandı | root.eix / root.epk, 102 kayıt, XTEA + LZO |
| .fkgames v1 | Uygulandı, birim test | Şifresiz, sıkıştırmasız, SHA-256 |
| EIX/EPK Type 0,1,3,4,5,6 | Desteklenmiyor | Bağımsız örnek yok |
| Metin2 istemci .fkgames okuma | Yok | İstemci kaynağı yok |
| AES-256-GCM | Yok | Bu özellik uygulama formatına henüz bağlanmadı |

## Deneysel / kısmi inceleme

- data00.mdp: Type 2 XTEA + LZO1X ile 55/55 blok açıldı; özgün dosya adları için data00.mdx indeksi çözülmedi.
- property.mdp: şifresiz MCOZ + LZO1X kayıtları okunabiliyor; örnek dosyanın son 3.082 baytı henüz sınıflandırılmadı.
- data00.mdx / property.mdx: indeks şeması ve şifreleme anahtarı doğrulanmadı.
- Emperia2 uzantısız root: MCOZ/SZP3 imzaları bulundu; içerik çözülemedi.
- Battle2 root.pak: PAK başlığı ve indeks konumu/sayısı tanımlandı; indeks çözülemedi.

Kısmi inceleme, tam paket desteği anlamına gelmez. Bu biçimler uygulamada destekleniyor olarak gösterilmemelidir. Ayrıntı: docs/MDP_FORMAT.md.
