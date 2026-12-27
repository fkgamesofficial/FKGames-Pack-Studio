# Güvenlik ve lisans durumu

Bu belge gerçek durumu yazar. Uygulanmamış bir özellik burada tamamlandı sayılmaz.

## Uygulanan ve test edilen

Linux ortamında OpenSSL 3, libargon2 ve libzstd ile derlenip çalıştırıldı:

- AES-256-GCM şifreleme ve çözme. 16 bayt tag zorunlu. Bozuk tag ve yanlış anahtar reddediliyor.
- Argon2id parola türetme. 32 bayt anahtar. Aynı parola aynı sonucu verir, farklı parola vermez.
- HKDF-SHA256 pack anahtarı. Pack kimliği anahtarı değiştirir.
- CSPRNG nonce (`RAND_bytes`).
- Zstandard sıkıştırma ve açma. Yanlış beklenen boyut reddedilir. 64 MiB sınırı var.
- Dosya yedekleme. SHA-256 doğrulanır. Mevcut yedeğin üzerine yazılmaz.
- Dosya SHA-256 (`Integrity::fileHashHex`).

Test: `tests/test_crypto.cpp`. Bu ortamda 19/19 PASS.

Kütüphane yoksa ilgili işlev `NotImplemented` döner. Windows CI'da bu kütüphaneler yoksa derleme kırılmaz; işlev uygulanmamış kalır.

## Uygulanmayan

- Lisans KEY kapısı. Sunucu yok. Özel imzalama anahtarı depoya veya istemciye konmadı. Kapı açılırsa kullanıcı kendi uygulamasına giremez. Bu yüzden kapı eklenmedi.
- Çevrimiçi aktivasyon, iptal ve cihaz sıfırlama. Sunucu gerekli.
- AES-256-GCM arayüze bağlanmadı. Motor var, Şifreleme sayfası hâlâ pasif.
- Argon2id / HKDF / KeyStore kalıcı depolama ve Windows DPAPI yok.
- Zstd `.fkgames` v1 formatına bağlanmadı. v1 geriye dönük uyumluluk korunuyor.
- `Integrity::verifyPack` format doğrulaması yok. Sahte başarı dönmez.
- `root`, `root.pak`, `data00.mdp`, `data00.mdx` çözülmedi. Anahtar ve istemci binary yok.
- Windows EXE bu ortamda üretilmedi.

## Lisans için gereken

1. Sizin kontrol ettiğiniz lisans sunucusu.
2. Yalnızca sunucuda duran özel imzalama anahtarı.
3. İstemciye yalnızca açık doğrulama anahtarı.
4. Aktivasyon, iptal ve cihaz sıfırlama API'si.

Bunlar olmadan KEY sistemi çalışıyor denemez.
