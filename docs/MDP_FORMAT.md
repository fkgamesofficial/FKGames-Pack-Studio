# data00.mdp / data00.mdx / root / root.pak

Tarih: 2026-12-27. Örnekler `/workspace/attachments` üzerinde salt okunur denendi.

## data00.mdp — DOĞRULANDI (içerik)

55/55 blok açıldı.

Yapı:
- `MCOZ` başlık, 16 bayt.
- `+4` şifreli uzunluk, `+8` sıkıştırılmış uzunluk, `+12` açılmış uzunluk.
- Gövde: Type 2 veri anahtarıyla XTEA (32 tur).
- Çözülen gövde `MCOZ` + LZO1X. LZO, 4 baytlık önek atlanarak açılır.
- Anahtar: `78952482, 527348324, 1632942, 486274726`.

İlk blok 5879 bayt ve `# AYYILDIZ2 SIYAH TEMA` ile başlayan Python metnidir.
Dosya adları `.mdp` içinde yok.

Okuyucu: `src/format/mdp/MdpReader.cpp`. Deneysel. UI'ya tam destek olarak bağlanmadı.

## data00.mdx — ÇÖZÜLEMEDİ

`MDX1` + `MCOZ`. Type 2 indeks ve veri anahtarı LZO/EPKD üretmedi.
Muhtemel indeks. Dosya adları burada. Anahtar veya istemci binary gerekli.

## root (uzantısız) — ÇÖZÜLEMEDİ

`MCOZ` + `SZP3` @ 3364 + `SZP3TAIL`. Type 2 anahtarları gövdeyi açmadı.
SZP3 başlığında düz metin `root` var. Asıl veri anahtarı yok.

## root.pak — ÇÖZÜLEMEDİ

`PAK\0`. `+8 + +16 = dosya boyutu`. İndeks yüksek entropili. Anahtar yok.

## .anka2 / .x2 / .y — ÖRNEK EKSİK

Bu uzantılarda örnek dosya yok. Okuyucu yazılmadı.
