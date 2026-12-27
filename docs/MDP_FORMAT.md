# Ruby MDP/MDX, Emperia2 root, Battle2 root.pak

Tarih: 2026-12-27. Analiz kopyalar üzerinde yapıldı. Orijinal dosyalar değiştirilmedi.

## Ruby .mdp / .mdx — DOĞRULANDI (çift)

`Index` paket adlarını listeler (`property`, `data01` …). Her ad için `ad.mdx` indeks, `ad.mdp` veri.

### .mdx — açıldı

- Başlık: `MDX1` + `MCOZ`.
- Anahtar Ruby `metin2client.exe` 0x561c70 adresinden: `0x6d1c47a3, 0x2b98f05e, 0x91e3d7c4, 0x5a0f2b86`.
- Akış: XTEA, sonra 4 bayt `MCOZ` atlanıp LZO1X.
- Açılan veri `EPKD` sürüm 2, 192 baytlık kayıt.
- Kayıt: id, dosya adı (+4), hizalı boyut (+0xAC), nesne boyu (+0xB0), MDP ofseti (+0xB8), tür (+0xBC).

Ölçülen sonuçlar:
- `property.mdx`: 2586 kayıt, hepsinin adı var. İlk ad `property/reserve`.
- `data00.mdx`: 192 kayıt. Ofsetler `data00.mdp` bloklarıyla uyuşuyor. Adların çoğu boş. `networkmodule.py` ve `uimessenger.py` dolu.

### .mdp — tür 2 açıldı, tür 1 açılmadı

- Art arda `MCOZ` blokları.
- Tür 2: Type 2 veri anahtarıyla XTEA + LZO. `data00.mdp` 55/55 blok. İlk içerik `# AYYILDIZ2` Python metni.
- Tür 1: `+4 = 0`, XTEA yok. Gövde neredeyse düz metin. Standart LZO/zlib değil. Henüz açılmıyor.

Okuyucu: `src/format/mdp/MdpReader.cpp` (`MdpReader` + `MdxReader`). UI'ya tam destek olarak bağlanmadı.

## Emperia2 uzantısız root — ÇÖZÜLEMEDİ

İstemci: `metin2client.bin` (64-bit). `SZP3` ve `LZObject` izleri var. Type 2 ve Ruby anahtarları yok.

Yapı:
- `MCOZ` başlık. `+4=3344`, `+8=3318`, `+12=15564`. Gövde 20..3364.
- `SZP3` @ 3364. Düz metin ad `root`.
- `SZP3TAIL` @ 142826. Geri ofset 3364.
- `serverdefense.key` 16 bayt. XTEA ve AES denendi, `EPKD`/`MCOZ` çıkmadı.
- SZP3 başlığındaki 16 baytlık alanlar AES anahtarı olarak denendi, düz metin çıkmadı.

Eksik: SZP3 gövdesinin gerçek şifreleme anahtarı veya algoritması. İstemci anahtarı dosyaya gömülü gibi duruyor ama doğru sıra doğrulanmadı.

## Battle2 root.pak — ÇÖZÜLEMEDİ

İstemci: `battle2.bin` (64-bit). `PAK\0` karşılaştırması ve AES benzeri çağrı var.

Yapı:
- `PAK\0`, `+4=10` (sürüm), `+8=988481`, `+16=19620`, `+20=377`.
- `+8 + +16 = dosya boyutu`.
- İndeks yüksek entropili. 377 kayıt. Çözülmüş kayıt adımı kodda 64 bayt.
- Type 2 ve Ruby anahtarları istemcide yok.
- Anahtar çağırandan geliyor. Sabit anahtar bulunamadı.

Eksik: PAK indeks anahtarı. AES çağrısı var ama anahtar kaynağı doğrulanmadı.

## .anka2 / .x2 / .y — ÖRNEK EKSİK

Bu uzantılarda örnek dosya yok. Okuyucu yazılmadı.
