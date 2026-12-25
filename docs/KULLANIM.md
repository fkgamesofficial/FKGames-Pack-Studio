# FKGames Pack Studio — Kullanım

## Ne çalışır
- Type 2 EIX/EPK açma, listeleme, tek ve toplu çıkarma.
- Klasörden Type 2 paket oluşturma.
- Dosya ekleme, silme, değiştirme, yeniden adlandırma ve yeni paket olarak kaydetme.
- Paket karşılaştırma ve toplu çıkarma.
- EIX/EPK Type 2 → `.fkgames` v1 dönüşümü.
- `.fkgames` v1 okuma ve çıkarma (şifresiz).

## Ne çalışmaz
- Type 0, 1, 3, 4, 5, 6. Örnek olmadan desteklenmez.
- AES-256-GCM. Bu sürümde uygulanmadı; Şifreleme sayfasındaki buton kapalıdır.
- `.fkgames` dosyasını Metin2 istemcisinin okuması. İstemci kaynak kodu yok.

## Türkçe dosya adları
Orijinal pakette `0xDD` baytı `İ` olarak gösterilir ve Windows'a öyle çıkar.
Eski çıkarmada adı `M_DDTS.py` olan dosyadan yeni paket üretilirse paket o adı saklar.
Yeni paketi, doğru adla çıkarılmış klasörden oluşturun.

## Discord
Sağ alttaki düğme `fkgamesofficial` adını kopyalar. Gerçek davet bağlantısı kayıtlı değilse URL açılmaz.


## Dönüştürme
Type 2 EIX/EPK → .fkgames v1 çalışır. Başarılıysa çıktı yolu ve boyut gösterilir. Hata olursa mesaj boş kalmaz.

## Boş dosya
0 bayt dosya Type 2 MCOZ ile yazılamaz. Eklenirse uyarı verilir, kayıt reddedilir, sessizce atlanmaz.


## Son düzeltmeler
Discord yalnızca sağ üstte: Discord: FKGamesOfficial.
Onay pencereleri Evet/Hayır.
Paket Oluştur ekranında EIX ve EPK yolları ayrıdır.
AES ve istemci okuma uygulanmadı.
