# Dil Denetimi

## Altyapı
- `src/ui/I18n.h`: `isEnglish()`, `tr2()`, `tSelect()` vb.
- `src/ui/Messages.h`: `msg()` ve TR→EN katalog.
- Dil tercihi `QSettings("FKGames","PackStudio")` altında `language` anahtarında saklanır. Yeniden başlatmada korunur.
- Anında uygulama: `retranslate()` çağrıları mevcut. Tüm sayfalarda doğrulanmadı.

## Çeviri kullanan dosyalar
- AnalysisPage.cpp: msg/tr2 34
- BatchPage.cpp: 18
- ComparePage.cpp: 17
- ConvertPage.cpp: 16
- DashboardPage.cpp: 14
- LogPage.cpp: 8
- PackCreatePage.cpp: 29
- PackExplorerPage.cpp: 15
- SecurityPage.cpp: 4
- SettingsPage.cpp: 9
- UnpackPage.cpp: 45
- MainWindow.cpp: 36

## Kalan sabit QStringLiteral
- AnalysisPage.cpp: 72
- BatchPage.cpp: 11
- ComparePage.cpp: 14
- ConvertPage.cpp: 25
- DashboardPage.cpp: 31
- LogPage.cpp: 10
- PackCreatePage.cpp: 22
- PackExplorerPage.cpp: 47
- SecurityPage.cpp: 9
- SettingsPage.cpp: 43
- UnpackPage.cpp: 50
- MainWindow.cpp: 100

## Sonuç
Tam i18n tamamlanmadı. Menü, başlık ve Paket Aç ana mesajları çevriliyor. Diğer sayfalarda hâlâ sabit metinler var. Bunları gizlemiyorum.
