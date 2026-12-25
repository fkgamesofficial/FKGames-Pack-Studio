# Stage 4 — Bağımsız EIX/EPK içerik doğrulaması

Durum: bağımsız manifest eklendi. Test `test_independent_manifest_102`.

## Kaynak

`tests/fixtures/eter/expected_manifest.json` PackMakerLite çıktı klasöründen üretildi.
FKGames okuyucusunun kendi çıktısından türetilmedi.
Manifest `id` alanı sıralı indekstir, EIX kayıt ID'si değildir.
Eşleştirme dosya adı ID'siyle değil, boyut ve SHA-256 içeriğiyle yapılır.

İki özel karakterli dosyada adlar farklıdır, içerik hash'i aynıdır:

- PackMakerLite `dragon_soul_refine_settingsMİTS.py` / okuyucu `dragon_soul_refine_settingsM_DDTS.py`
  boyut 1270, SHA-256 `3c0aacc8b3553f5c9e21749d52e6908dc98137f15aaf9e78bece11d6f4ed72c9`
- PackMakerLite `uidragonsoul--MİTSİ.py` / okuyucu `uidragonsoul--M_DDTS_DD.py`
  boyut 46679, SHA-256 `ccfff38f3031781c5006dd5baafe22be40c2cf8e422696a846f56221a8ba41b3`

`playersettingmodule.py` ve `playersettingmodule - Kopya.py` aynı içeriğe sahiptir.
Karşılaştırma hash çoklu kümesiyle yapılır; biri diğerinin yerine sayılmaz.

Kaynak hash'ler:

- `root.eix`: `eb1249dca8452004133e2bc6695044c74faddcbf9a727ad8fbcd1eaf9b911571`
- `root.epk`: `53df02980b6ea0823829e7c63a39d962cae60e2a639a3da6f73db95fbba8e807`

PackMakerLite test sırasında çalıştırılmaz.
