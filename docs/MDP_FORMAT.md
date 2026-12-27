# Ruby2 MDP/MDX, Emperia2 root ve Battle2 PAK incelemesi

Tarih: 2026-12-27. Gönderilen üç ZIP salt okunur incelendi; ZIP CRC kontrolleri başarılı. EXE/BIN dosyaları çalıştırılmadan statik olarak incelendi.

## Ruby2 — data00.mdp

**İçerik blokları doğrulandı: 55/55.**

- 16 bayt MCOZ başlığı.
- +4: şifreli uzunluk; +8: LZO sıkıştırılmış uzunluk; +12: açılmış uzunluk.
- Gövde, Type 2 veri anahtarıyla 32 turlu XTEA kullanıyor.
- Şifre çözümünden sonra MCOZ imzası ve LZO1X akışı geliyor.
- İlk blok 5.879 bayt; '# AYYILDIZ2 SIYAH TEMA' ile başlayan Python metni.

MdpReader bu blok biçimini okur. Ancak MDX indeksi çözülmeden blokların özgün dosya adları eşleştirilemez; bu nedenle bu sonuç tam paket desteği değildir.

## Ruby2 — property.mdp

**Şifresiz MCOZ/LZO kayıtları bulundu.**

- Kayıt başlığı 16 bayt MCOZ; +4 alanı sıfır.
- +8 sıkıştırılmış, +12 açılmış uzunluk.
- Başlığın ardından ikinci bir MCOZ imzası ve LZO1X akışı geliyor.
- Salt okunur taramada 2.572 geçerli kayıt açıldı; 1.699 kayıtta buildingfile yolu bulundu.
- Örnek kayıtlar d:/ymir work/zone/ydragon/...gr2 yollarını ve propertyname, propertytype, shadowflag alanlarını içeriyor.
- Son çözülen kayıttan sonra kalan 1.718 bayt henüz sınıflandırılmadı.

MdpReader artık hem şifreli data00.mdp hem de şifresiz property.mdp kayıt biçimini okuyacak şekilde genişletildi. Bu, property.mdp içindeki kayıtları çıkarır; tek başına MDX indeksinin yerini tutmaz.

## Ruby2 — Index ve MDX

Ruby ZIP'indeki Index; property, data01–data16, logo01, logo02 ve üç alune_* paket adını listeliyor. Gönderilen ZIP'te data00.mdp/.mdx, property.mdp/.mdx ve ilgili istemci EXE'si var; data01–data16 dosyaları ZIP'te yok. TXT klasör ağacı bu dosyaların tam istemci klasöründe bulunduğunu gösteriyor.

data00.mdx ve property.mdx MDX1 + MCOZ ile başlıyor. Denenen Type 2 indeks ve veri XTEA anahtarları bu örneklerde geçerli iç MCOZ/LZO çıktısı üretmedi. İndeks şeması ve MDX şifrelemesi doğrulanmadı. Ruby istemci EXE'sinde LZObject hata dizeleri, XTEA, MCOZ, EncryptIndex ve RetrieveHybridCryptPackKeys sembol dizeleri bulundu; Type 2 anahtar DWORD dizileri EXE içinde mevcut. Bu statik bulgular tek başına MDX anahtarını veya algoritmasını kanıtlamıyor.

## Emperia2 — uzantısız root

Dosya 142.842 bayt ve MCOZ ile başlıyor. İlk MCOZ başlığındaki alanlar: şifreli 3.344, sıkıştırılmış 3.318, açılmış 15.564 bayt. Type 2 veri ve indeks anahtarları geçerli iç MCOZ/LZO üretmedi.

Dosyada 3.364 ofsetinde SZP3, son bölümünde SZP3TAIL imzaları ve root metni var. Emperia2.exe içinde LZO1X ve CRC32 dizeleri; metin2client.bin içinde LZObject hata dizeleri, MCOZ ve kriptografi kütüphanesi izleri bulundu. serverdefense.key dosyasının varlığı tek başına bunun paket anahtarı olduğunu göstermiyor; anahtar olarak kullanılmadı. Root okuyucusu için algoritma/anahtar henüz doğrulanmadı.

## Battle2 — root.pak

Dosya 1.008.101 bayt ve PAK\\0 imzasıyla başlıyor. Başlık alanları:
- +4: sürüm 10
- +8: indeks ofseti 988.481
- +12: sıfır
- +16: indeks boyutu 19.620
- +20: kayıt sayısı 377

İndeks dosya sonunda bulunuyor; 377 × 52 = 19.604 bayt ve indeks boyutundan 16 bayt fark var. İndeks içeriği şifreli/yüksek entropili görünüyor; kayıt alanları henüz çözülemedi. battle2.bin içinde MCOZ ve LZObject dizeleri bulundu, ancak bu bilgi indeks şifrelemesini çözmeye yetmedi.

## Destek durumu

- data00.mdp: blok içeriği açılıyor; özgün adlar için MDX çözümü eksik.
- property.mdp: MCOZ/LZO kayıtları açılıyor; son 1.718 bayt sınıflandırılmadı.
- data00.mdx / property.mdx: indeks okuyucu için yeterli şema/anahtar yok.
- Emperia2 root: desteklenmiyor; SZP3 çevresi tanımlandı, içerik şifrelemesi çözülmedi.
- Battle2 root.pak: başlık ve indeks konumu/sayısı tanımlandı; indeks çözülmedi.

Çözülmeyen biçimler uygulamada destekleniyor olarak gösterilmemelidir. EIX/EPK Type 2 ve .fkgames v1 mevcut yolları bu inceleme kapsamında değiştirilmedi.
