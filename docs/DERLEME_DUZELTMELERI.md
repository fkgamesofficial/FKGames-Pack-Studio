# Windows Qt 6.12.1 MinGW derleme düzeltmeleri

Bu dosya, Windows'ta alınan iki derleme hatasının kaynak koda işlendiğini belgeler.

## MainWindow.cpp
- Hata: `QScreen` incomplete type.
- Düzeltme: `#include <QScreen>` eklendi.
- `#include <QMenuBar>` korundu.

## PackExplorerPage.cpp
- Hata: `addFile()` içinde yanlışlıkla kopyalanmış `confirmAction()` `row` kullanıyordu. `row` bu kapsamda yoktu.
- Düzeltme: `addFile()` yeniden yazıldı. Onay yalnızca eklenecek dosya adını gösterir. `row` kullanılmaz.
- `setBusy()`: Ekle düğmesi paket açıkken etkin. Sil, değiştir, yeniden adlandır ve kaydet dosya varken etkin.

## Derleme durumu
Qt 6.12.1 MinGW bu ortamda yok. Windows UI derlemesi burada yapılmadı ve başarılı iddia edilmez.
Type 2 çekirdek testleri bu ortamda çalıştırıldı.
