# Test Kanıtı

## Ortam
- İşletim sistemi: Linux 6.12.8 x86_64
- Derleyici: g++ (Debian 12.2.0-14+deb12u1) 12.2.0
- CMake: kurulu değil. Bu testler CMake/ctest ile çalıştırılmadı. g++ ile derlendi.

## Derleme
```
g++ -std=c++20 -I. -Isrc ... -c src/format/fkgames/FkGamesReader.cpp ...
g++ ... -o /tmp/sec tests/test_fkgames_security.cpp ... -lstdc++fs
```
LINK:0

## test_fkgames_security
```
PASS: valid write
PASS: valid extract
PASS: extracted file exists
PASS: overflow offset rejected
PASS: parent path rejected
PASS: absolute path rejected
PASS: bad hash rejected
PASS: drive letter rejected
PASS: corrupt index rejected
PASS: direct symlink did not write outside
PASS: direct symlink rejected
PASS: nested parent symlink rejected
PASS: nested symlink did not write outside
=== SECURITY: Passed=13 Failed=0 ===
```

## test_profile_skeleton
```
PASS: missing profile rejected
PASS: unverified loads
PASS: unverified stays false
PASS: verified without keySource rejected
=== PROFILE: Passed=4 Failed=0 ===
```

## test_fkgames
```
PASS: batch both ok
=== FKGAMES: Failed=0 ===
```

## test_eixepk
```
=== EIX/EPK RESULT: Passed=39 Failed=0 ===
```

## Toplam
- Güvenlik: 13/13 PASS
- Profil: 4/4 PASS
- fkgames: Failed=0
- eixepk: 39/39 PASS

CMake testi değildir. g++ çıktısıdır.
