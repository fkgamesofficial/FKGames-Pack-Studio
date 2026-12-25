# .fkgames v1

Tek dosya. Little-endian.

- 0: 8 bayt `FKGAMES\\0`
- 8: uint16 major = 1
- 10: uint16 minor = 0
- 12: sıkıştırma (0 = yok)
- 13: şifreleme (0 = yok)
- 14: uint16 ayrılmış
- 16: uint32 kayıt sayısı
- 20: uint32 indeks boyu
- 24: 32 bayt yük SHA-256
- 56: indeks
- ardından dosya içerikleri

Kayıt: uint16 ad uzunluğu, UTF-8 ad, uint64 boyut, uint64 ofset, 32 bayt SHA-256.

İstemci bu dosyayı okumaz. Entegrasyon için istemci kaynak kodu gerekir.
