# Windows derleme (Qt 6.12.1 MinGW 64-bit)

Bu paket kaynak koddur. Windows EXE bu ortamda üretilemedi; Qt yok.

1. Qt Creator → Qt 6.12.1 MinGW 64-bit kiti.
2. `FKGamesPackStudio-UI2` klasörünü açın (CMake).
3. Release ile derleyin.
4. `windeployqt FKGamesPackStudio.exe` ile Qt DLL ve platform eklentilerini kopyalayın.
5. Temiz bir Windows'ta EXE'ye çift tıklayın. Önce açılış ekranı, sonra ana pencere gelmeli.

Eksik DLL olursa `windeployqt` çıktısını EXE ile aynı klasöre koyun.
