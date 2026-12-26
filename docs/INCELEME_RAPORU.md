# İnceleme ve düzeltme raporu

## Düzeltilen hatalar
- Paket Aç seçili çıkarma, `.fkgames` için yanlışlıkla EIX/EPK okuyucusuna gidiyordu. Seçili çıkarma artık `FkGamesFormat::extractIndices` kullanır. Tümünü çıkarma bozulmadı.
- Toplu işlem yalnızca EIX/EPK açıyordu. `.fkgames` artık kendi okuyucusuyla çıkarılır.
- Çıkarma klasörü ayarı diyalog başlangıç yolu olarak kullanılır ve yeniden başlatmada korunur.
- Dil seçimi kaydedilir. Onay düğmeleri diline göre Evet/Hayır veya Yes/No olur.
- Dosya yöneticisi yol dönüşümü `toStdWString` kullanır.
- `.fkgames` çıkarmada hedef yol kök klasörün dışına çıkamaz.
- `build` ve `.qtcreator` `.gitignore` ile kaynak deposundan çıkarılır.

## Testler
- test_fkgames: 9/9 PASS. Seçili çıkarma, seçilmeyen dosyanın yazılmaması, hatalı indeks reddi ve bozulma tespiti dahil.
- test_eixepk: 39/39 PASS. Type 2 açma, çıkarma, iptal ve eksik EPK korunuyor.

## Desteklenen
- Type 2 EIX/EPK: okuma, yazma, listeleme, çıkarma.
- `.fkgames` v1: şifresiz, sıkıştırmasız, SHA-256. Uygulama okur. Metin2 istemcisi okumaz.

## Desteklenmeyen
- Type 0, 1, 3, 4, 5, 6: örnek yok.
- root, root.pak, .mdp, .mdx: bu ortamda dosya içeriğine erişim yok. İmza tek başına paket kanıtı değil. Okuyucu yazılmadı.
- AES-256-GCM, Argon2id, HKDF, Zstandard: uygulanmadı ve test edilmedi.
- PackSessionManager open/close: NotImplemented. Çalışıyor gibi gösterilmez.

## Dil
- Dil seçimi kalıcıdır.
- Menü, sayfa ve tüm düğmelerin tam çevirisi tamamlanmadı.

## Windows
- Qt 6.12.1 MinGW bu ortamda yok. EXE üretilmedi.

## Kullanıcının Windows'ta yapması gerekenler
- Orijinal Type 2 paketi aç, listele, seçili ve tümünü çıkar.
- `.fkgames` oluştur, aç, yalnızca seçilen dosyayı çıkar.
- Türkçe karakterli klasör yolunda paket aç.
- Ayarlardaki çıkarma klasörünü kaydet, uygulamayı kapatıp aç.
- Dil seç, uygulamayı kapatıp aç.
