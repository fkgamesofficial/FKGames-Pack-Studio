# Windows Güvenlik QA

Bu ortamda Windows testi yapılmadı. Linux sonuçları Windows testi değildir.

## Kontrol listesi
1. Çıkarma klasöründe junction oluştur. Çıkarma reddedilmeli veya junction dışına yazmamalı.
2. Çıkarma klasörünün üst dizininde junction oluştur. Aynı kontrol.
3. `C:foo.txt` ve mutlak yol kayıtları reddedilmeli.
4. `..` içeren ad reddedilmeli.
5. 2 GiB üzeri .fkgames reddedilmeli.
6. Bozuk hash reddedilmeli.

## Not
Windows reparse point desteği bu sürümde doğrulanmadı.
