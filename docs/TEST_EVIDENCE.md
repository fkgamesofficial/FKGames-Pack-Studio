# Test Kanıtı

Ortam: Linux 6.12.8 x86_64, g++ 12.2.0. CMake yok.

## test_fkgames_security (benzersiz /tmp dizini)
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
4/4 PASS (önceki çalıştırma).

## test_fkgames
```
PASS: batch both ok
=== FKGAMES: Failed=0 ===
```

## test_eixepk
```
=== EIX/EPK RESULT: Passed=39 Failed=0 ===
```

CMake testi değildir.
