# Test raporu

## Analiz edilen örnekler
- root: MCOZ, paket okuyucusu yazılmadı.
- root.pak: PAK, kayıt düzeni doğrulanmadı.
- alune_parts_effects.mdp: model/efekt, paket değil.
- data02.mdx: MDX1+MCOZ model, paket değil.
SHA-256 değerleri docs/ORNEK_ANALIZ.md içindedir. Orijinaller değiştirilmedi.

## Boyut sınırı
Type 2 MCOZ alanları uint32. Eski 64 MiB sınır uygulama tavanıydı.
Tavan 512 MiB yapıldı. 4 GiB üstü format olarak yazılamaz.
70 MiB dosya yazıldı, açıldı, boyut doğrulandı. PASS.

## Stage 5
50/50 PASS. 8035 kayıt ve boş dosya reddi dahil.

## .fkgames
Paket Aç filtresine eklendi. Listeleme ve tümünü çıkarma bağlandı.
Şifreleme yok. İstemci okuyucusu yok.

## Windows
Qt 6.12.1 MinGW bu ortamda yok. EXE üretilmedi.

## Uygulanmayan
Type 0-6, AES-256-GCM, Argon2id, istemci entegrasyonu, tek dosyalı doğrulanmış okuyucu.
Dil seçici eklendi; tüm metinlerin çevirisi tamamlanmadı.
