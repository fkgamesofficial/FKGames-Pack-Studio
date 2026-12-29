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

## Emperia2 — uzantısız root

Dosya 142.842 bayt ve MCOZ ile başlıyor. İlk MCOZ başlığındaki alanlar: şifreli 3.344, sıkıştırılmış 3.318, açılmış 15.564 bayt. Type 2 veri ve indeks anahtarları geçerli iç MCOZ/LZO üretmedi.

Dosyada 3.364 ofsetinde SZP3, son bölümünde SZP3TAIL imzaları ve root metni var. Emperia2.exe içinde LZO1X ve CRC32 dizeleri; metin2client.bin içinde LZObject hata dizeleri, MCOZ ve kriptografi kütüphanesi izleri bulundu. serverdefense.key dosyasının varlığı tek başına bunun paket anahtarı olduğunu göstermiyor; anahtar olarak kullanılmadı. Root okuyucusu için algoritma/anahtar henüz doğrulanmadı.

## Battle2 — root.pak

Dosya 1.008.101 bayt ve PAK\\0 imzasıyla başlıyor. Başlık alanları:
- +4: sürüm 10
- +8: indeks ofseti 988.481
- +12: sıfır
- +16: indeks boyutu 19.620
- +20: kayıt sayısı 377

İndeks dosya sonunda bulunuyor; 377 × 52 = 19.604 bayt ve indeks boyutundan 16 bayt fark var. İndeks içeriği şifreli/yüksek entropili görünüyor; kayıt alanları henüz çözülemedi. battle2.bin içinde MCOZ ve LZObject dizeleri bulundu, ancak bu bilgi indeks şifrelemesini çözmeye yetmedi.

## Destek durumu

- data00.mdp: blok içeriği açılıyor; özgün adlar için MDX çözümü eksik.
- property.mdp: MCOZ/LZO kayıtları açılıyor; son 1.718 bayt sınıflandırılmadı.
- data00.mdx / property.mdx: indeks okuyucu için yeterli şema/anahtar yok.
- Emperia2 root: desteklenmiyor; SZP3 çevresi tanımlandı, içerik şifrelemesi çözülmedi.
- Battle2 root.pak: başlık ve indeks konumu/sayısı tanımlandı; indeks çözülmedi.

Çözülmeyen biçimler uygulamada destekleniyor olarak gösterilmemelidir. EIX/EPK Type 2 ve .fkgames v1 mevcut yolları bu inceleme kapsamında değiştirilmedi.
