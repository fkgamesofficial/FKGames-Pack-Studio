# Stage 5 — Type 2 paket yazma

Tamamlananlar:

- LZO1X literal sıkıştırma. Mevcut açıcı ile roundtrip doğrulandı.
- MCOZ encode. 16 bayt başlık, şifreli veri +0x10, XTEA 8 bayt hizası.
- EIX indeks üretimi. 192 bayt kayıt, sürüm 2, type 2.
- EPK blokları 256 bayt hizalı. Dolgu örnekteki gibi 0x00.
- Yeni paket, ekleme, silme, değiştirme, yeniden paketleme.
- Kaynak paketin üzerine yazma reddedilir.
- Geçici dosya, okuyucu doğrulaması, yedek ve geri alma.

Bilinmeyen alanlar:

- +0xA8 aralığı ve +0xB4 sıfır yazılır. Anlamları tahmin edilmedi.
- Örnekteki 15-22 baytlık ek XTEA dolgusu yeniden üretilmedi.

PackMakerLite bağımsız doğrulaması bu ortamda yapılmadı.
Boş dosya Type 2 MCOZ başlığı sıfır boyutu reddettiği için yazılmaz.
