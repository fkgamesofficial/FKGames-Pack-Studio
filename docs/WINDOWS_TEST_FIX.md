# Windows test düzeltmeleri

## Yapılanlar
- Toplu işlem klasöründe .eix ve .fkgames birlikte aranır. .fkgames kendi okuyucusuyla çıkarılır. Hatalı paket diğerlerini durdurmaz.
- Karşılaştırma .fkgames seçebilir. Aynı isim, farklı SHA-256 değişen sayılır. EIX/EPK karşılaştırması korundu.
- Sağ üst Yardım penceresine Discord: FKGamesOfficial eklendi. Aç düğmesi https://discord.gg/wsTXZMfReQ adresini açar. Menüdeki bağlantı duruyor.
- Dil seçimi menü ve sol listeyi Türkçe/İngilizce değiştirir ve kaydeder.
- Çıktı klasörü ayarı paket oluşturma varsayılan yolunda kullanılır. Çıkarma klasörü diyalog başlangıcıdır.

## Test
- test_fkgames: 14/14 PASS. Seçili çıkarma, karşılaştırma ve toplu .fkgames dahil.
- test_eixepk: 39/39 PASS.

## Tamamlanmayan
- Sayfa içi buton, etiket ve diyalog metinlerinin tamamı henüz çevrilmedi. Dil değişince menü değişir, sayfa gövdesi çoğunlukla Türkçe kalır.
- Type 0-6, AES-256-GCM, Argon2id, istemci okuyucusu yok.
- Qt bu ortamda yok. Windows EXE üretilmedi.
