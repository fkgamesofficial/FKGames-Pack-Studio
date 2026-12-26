# Dört gerçek dosya — v2.4.0 analizi

Dosyalar incelendi. Format doğrulanmadan okuyucu yazılmadı.

## root (uzantısız, 142842 bayt)
- SHA-256: bc1d4c17135961d3f2f9fe7dd37704f60c5a81a697d19276d79cae9fb754be4e
- İlk 4 bayt: MCOZ
- +4 = 3344, +8 = 3318, +12 = 15564
- Gövde 142826 bayt. +4 alanı gövde uzunluğuyla eşleşmiyor.
- Sonda SZP3TAIL (offset 142826), ardından `$`, CR, 2.
- İlk 10 bin baytta 256 farklı bayt. Yüksek entropi. Şifreli veya sıkıştırılmış veri.
- Tek MCOZ. İçeride dosya listesi veya açılabilir kayıt doğrulanmadı.
- Sonuç: MCOZ konteyneri. Okuyucu yok. Anahtar, algoritma ve indeks yapısı eksik.

## root.pak (1008101 bayt)
- SHA-256: c5dfbf6e14b01d6e93dbacd7eb83cef4f46d5c734cc1bf94f3095bba774a160b
- İlk 4 bayt: PAK\0
- +4 = 10, +8 = 988481, +16 = 19620, +20 = 377
- Okunabilir dosya adı yok. İlk 10 bin baytta 256 farklı bayt.
- Sonuç: PAK konteyneri. İndeks ve algoritma doğrulanmadı. Okuyucu yok.

## data00.mdp (16058352 bayt)
- SHA-256: 07553e8dee3e57039e65896e6cf406bce014ca33cbfe8cbef5063ba075f02de5
- İlk 4 bayt: MCOZ. Dosyada 179 kez MCOZ geçiyor.
- Offsetler 256 hizalı değil (2/179).
- 20 bayt başlık + +4 uzunluk yalnızca ilk blokta denendi; sonraki MCOZ bu kurala uymuyor.
- Sonuç: MCOZ verisi içeriyor. Çıkarılabilir dosya listesi doğrulanmadı. Okuyucu yok.

## data00.mdx (5352 bayt)
- SHA-256: 3bea889beafa24f603b4ac7ac071afd2cb6e995becb2c28b494ceeab37720825
- İlk 4 bayt: MDX1, ardından MCOZ.
- MCOZ +4 = 5328. Dosya-20 = 5332. 4 bayt fark.
- MDP ile eşleşme doğrulanmadı.
- Sonuç: MDX1 indeks benzeri. Kayıt yapısı doğrulanmadı. Okuyucu yok.

Eksik bilgi: anahtar, şifreleme/sıkıştırma algoritması, indeks kayıt boyutu ve MDP-MDX eşleşme kuralı.
Bu dört format Paket Aç, Dosya Yöneticisi, Toplu İşlem ve Karşılaştırma'ya eklenmedi.
