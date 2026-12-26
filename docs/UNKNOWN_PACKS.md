# Dört gerçek dosya — çözülen yol ve engel

## root (MCOZ+SZP3)
- İlk 20 bayt MCOZ. +4 = 3344, +8 = 3318, +12 = 15564.
- 20 + 3344 = 3364. Bu ofsette SZP3 başlığı ve düz metin adı `root` var.
- Dosya sonunda SZP3TAIL, geri ofset 3364.
- Bilinen Type 2 indeks anahtarı (45129401, 92367215, 681285731, 1710201) bu MCOZ gövdesini açmıyor. LZO sonucu yok.
- Engel: bu dosyayı üreten istemcinin XTEA anahtarı. Anahtar olmadan çıkarma uydurulamaz.

## root.pak (PAK)
- İlk 4 bayt PAK\\0. +4 = 10. +8 = 988481. +16 = 19620.
- 988481 + 19620 = 1008101 = dosya boyutu. Bölünme doğrulandı.
- 377 * 52 = 19604. İndeks boyutuyla 16 bayt fark. İndeks bölgesi yüksek entropi.
- Engel: indeks şifreli. Anahtar yok.

## data00.mdp (MCOZ)
- İlk 4 bayt MCOZ. Dosyada 179 MCOZ. Offsetler 256 hizalı değil.
- Bilinen Type 2 anahtarı açmıyor.

## data00.mdx (MDX1+MCOZ)
- İlk 4 bayt MDX1, ardından MCOZ. +4 = 5328. Dosya-20 = 5332. 4 bayt fark.
- MDP ile eşleşme doğrulanmadı.

## Yol
Bu dört dosya tanınıyor. Çıkarma için anahtar veya bu paketi üreten istemci kaynak kodu gerekli. Sahte okuyucu yazılmadı.
