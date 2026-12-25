# Multi-Files Profile System

## Amaç

Aynı Pack Studio kurulumunu Anka2, TurkMMO files, özel X/Y/Z altyapıları için kullanmak.

## Profil alanları

- `id`, `displayName`, `notes`
- `packDirectory`, `clientRoot`
- Kaynak / çıktı format tercihleri
- Index / sıkıştırma / şifreleme ipuçları (analiz + kullanıcı onayı)
- `encryptFkGamesByDefault`, `defaultCompressionLevel`
- `formatConfidence`, `userConfirmedFormat`

## Bağımsızlık

Bir profilin ayarları diğerini değiştirmez. Aktif profil UI durum çubuğunda görünür.

## Analiz

Aşama 1: uzantı taraması (`.eix`/`.epk`/`.fkgames`).  
Aşama 2+: magic / type doğrulama; emin değilse onay diyaloğu.

## Eklenti (gelecek)

Mesajınızda kesilen “Eklenti mimarisi” maddesi için plan: format eklentileri `IPackFormat` üzerinden; profil şablonları JSON; isteğe bağlı script kancaları sonraki aşamalarda netleştirilecek.
