# Sonraki aşama kabul kriteri — uzantıdan bağımsız format tespiti

Bu belge hedef kaydıdır. Bu aşamada uygulanmadı. Type 2 okuyucu davranışı değişmedi.

## Hedef

Uygulama yalnızca `.eix` ve `.epk` uzantısına bağlı kalmamalı. Uzantısız ve farklı uzantılı Metin2 pack dosyaları içerik ve yapı analizine göre tanınabilmeli.

## Kabul kriterleri

- Uzantı format tespiti için zorunlu koşul olmamalı.
- Önce imza, başlık, boyut, indeks yapısı ve içerik bütünlüğü analiz edilmeli.
- Tespit `IPackFormat` ve `PackFormatRegistry` üzerinden modüler kalmalı.
- EIX/EPK çifti uzantıdan bağımsız yapısal kontrollerle eşlenmeli.
- Bir çiftin birlikte açılması, aitlik doğrulanmadan yapılmamalı.
- Belirsiz formatta tahmin ve güven düzeyi gösterilmeli; kesin destek iddia edilmemeli.
- Bilinmeyen tür için açıklayıcı analiz raporu üretilmeli.
- Orijinal dosyalar değiştirilmemeli.
- Type 0, 1, 3, 4, 5 ve 6 gerçek örnek ve bağımsız doğrulama olmadan desteklenmiş sayılmamalı.
- Mevcut doğrulanmış Type 2 davranışı korunmalı.
