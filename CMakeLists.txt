cmake_minimum_required(VERSION 3.21)
project(FKGamesPackStudio VERSION 3.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTORCC OFF)
set(CMAKE_AUTOUIC OFF)

option(FKGAMES_BUILD_TESTS "Build unit tests" ON)
option(FKGAMES_BUILD_UI "Build Qt UI application" ON)

# -----------------------------------------------------------------------------
# Core library (no Qt)
# -----------------------------------------------------------------------------
add_library(fkgames_core STATIC
    src/core/Types.cpp
    src/core/Paths.cpp
    src/core/Workspace.cpp
    src/util/Logger.cpp
    src/util/Hash.cpp
    src/util/FileIo.cpp
    src/format/PackFormatRegistry.cpp
    src/format/eter/EixEpkReader.cpp
    src/format/eter/EixEpkWriter.cpp
    src/format/eter/Xtea.cpp
    src/format/eter/Lzo1x.cpp
    src/format/eter/McozObject.cpp
    src/format/eter/EixIndexParser.cpp
    src/format/eter/EpkDataReader.cpp
    src/format/mdp/MdpReader.cpp
    src/format/mdp/MdpMdxFormat.cpp
    src/format/probe/UnknownPackProbe.cpp
    src/format/fkgames/FkGamesReader.cpp
    src/format/fkgames/FkGamesWriter.cpp
    src/engine/PackReader.cpp
    src/engine/PackWriter.cpp
    src/engine/CompressionManager.cpp
    src/engine/EncryptionManager.cpp
    src/engine/Integrity.cpp
    src/engine/BatchProcessor.cpp
    src/engine/PackSession.cpp
    src/security/KeyDerivation.cpp
    src/security/KeyStore.cpp
    src/security/Nonce.cpp
    src/security/license/LicenseGate.cpp
    src/security/integrity/IntegrityManifest.cpp
    src/format/fkgames/v2/FkGamesV2.cpp
    src/format/fkgames/v3/FkGamesV3.cpp
    src/compare/PackComparer.cpp
    src/backup/BackupManager.cpp
    src/profile/ProjectProfile.cpp
    src/analysis/PackAnalysis.cpp
    src/analysis/AnalysisHistory.cpp
    src/format/profile/FormatProfile.cpp
)

target_include_directories(fkgames_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Prefer system paths; also search common MinGW/MSYS2 locations on Windows CI
set(_fkgames_lib_paths "")
if(WIN32)
  list(APPEND _fkgames_lib_paths
    "C:/msys64/mingw64/lib"
    "C:/msys64/usr/lib"
    "C:/msys64/mingw64/bin"
  )
  # MSYS2 import libraries use the .dll.a suffix
  set(CMAKE_FIND_LIBRARY_SUFFIXES ".dll.a" ".a" ".lib" ".dll")
endif()
# Prefer MinGW import libraries (.dll.a) over raw DLLs.
# On Windows, explicitly search MSYS2 paths first and never accept System32 DLLs.
if(WIN32)
    set(_fkgames_crypto_hints
        "C:/msys64/mingw64/lib"
        "C:/msys64/ucrt64/lib"
        "C:/msys64/clang64/lib"
        "${CMAKE_PREFIX_PATH}/lib"
    )
    find_library(FKGAMES_LIBCRYPTO
        NAMES libcrypto.dll.a crypto.dll.a libcrypto-3.dll.a
        PATHS ${_fkgames_crypto_hints}
        NO_DEFAULT_PATH
        NO_CMAKE_FIND_ROOT_PATH
    )
    if(NOT FKGAMES_LIBCRYPTO)
        find_library(FKGAMES_LIBCRYPTO
            NAMES crypto libcrypto
            PATHS ${_fkgames_crypto_hints}
            NO_DEFAULT_PATH
        )
    endif()
else()
    find_library(FKGAMES_LIBCRYPTO NAMES crypto libcrypto
                 PATHS /usr/lib/x86_64-linux-gnu ${_fkgames_lib_paths})
endif()
# Vendored official Argon2 (phc-winner-argon2, CC0/Apache-2.0)
# Built as a static library so Windows MinGW does not need a system package.
add_library(argon2_vendor STATIC
    third_party/argon2/argon2.c
    third_party/argon2/core.c
    third_party/argon2/encoding.c
    third_party/argon2/thread.c
    third_party/argon2/ref.c
    third_party/argon2/blake2/blake2b.c
)
target_include_directories(argon2_vendor PUBLIC third_party/argon2)
if(WIN32)
    target_compile_definitions(argon2_vendor PRIVATE _WIN32)
endif()
set(FKGAMES_LIBARGON2 argon2_vendor)
if(WIN32)
    find_library(FKGAMES_LIBZSTD
        NAMES libzstd.dll.a zstd.dll.a
        PATHS ${_fkgames_crypto_hints}
        NO_DEFAULT_PATH
    )
    if(NOT FKGAMES_LIBZSTD)
        find_library(FKGAMES_LIBZSTD NAMES zstd libzstd PATHS ${_fkgames_crypto_hints} NO_DEFAULT_PATH)
    endif()
else()
    find_library(FKGAMES_LIBZSTD NAMES zstd libzstd
                 PATHS /usr/lib/x86_64-linux-gnu ${_fkgames_lib_paths})
endif()
if(FKGAMES_LIBCRYPTO)
    target_compile_definitions(fkgames_core PUBLIC FKGAMES_HAS_OPENSSL=1)
    target_link_libraries(fkgames_core PUBLIC ${FKGAMES_LIBCRYPTO})
    message(STATUS "OpenSSL crypto: ${FKGAMES_LIBCRYPTO}")
else()
    message(STATUS "OpenSSL crypto not found; AES-GCM/HKDF/nonce stay NotImplemented")
endif()
# Always use vendored Argon2
target_compile_definitions(fkgames_core PUBLIC FKGAMES_HAS_ARGON2=1)
target_link_libraries(fkgames_core PUBLIC argon2_vendor)
message(STATUS "Argon2: vendored phc-winner-argon2 (static)")
if(FKGAMES_LIBZSTD)
    target_compile_definitions(fkgames_core PUBLIC FKGAMES_HAS_ZSTD=1)
    target_link_libraries(fkgames_core PUBLIC ${FKGAMES_LIBZSTD})
    message(STATUS "Zstd: ${FKGAMES_LIBZSTD}")
else()
    message(STATUS "libzstd not found; Zstd stays NotImplemented")
endif()


target_compile_definitions(fkgames_core PUBLIC
    FKGAMES_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    FKGAMES_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    FKGAMES_VERSION_PATCH=${PROJECT_VERSION_PATCH}
)

# -----------------------------------------------------------------------------
# Tests (no Qt required)
# -----------------------------------------------------------------------------
if(FKGAMES_BUILD_TESTS)
    add_executable(fkgames_tests
        tests/test_analysis.cpp
    )
    add_executable(fkgames_crypto_tests
        tests/test_crypto.cpp
    )
    target_link_libraries(fkgames_crypto_tests PRIVATE fkgames_core)
    target_link_libraries(fkgames_tests PRIVATE fkgames_core)
    add_executable(fkgames_eixepk_tests
        tests/test_eixepk.cpp
    )
    target_link_libraries(fkgames_eixepk_tests PRIVATE fkgames_core)
    target_compile_definitions(fkgames_eixepk_tests PRIVATE
        FKGAMES_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    enable_testing()
    add_test(NAME fkgames_tests COMMAND fkgames_tests)
    add_test(NAME fkgames_crypto_tests COMMAND fkgames_crypto_tests)
    add_executable(fkgames_mdp_tests tests/test_mdp.cpp)
    target_link_libraries(fkgames_mdp_tests PRIVATE fkgames_core)
    add_test(NAME fkgames_mdp_tests COMMAND fkgames_mdp_tests)
    add_test(NAME fkgames_eixepk_tests COMMAND fkgames_eixepk_tests)
    add_executable(fkgames_unpack_tests
        tests/test_unpack_flow.cpp
    )
    target_link_libraries(fkgames_unpack_tests PRIVATE fkgames_core)
    target_compile_definitions(fkgames_unpack_tests PRIVATE
        FKGAMES_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    add_test(NAME fkgames_unpack_tests COMMAND fkgames_unpack_tests)
    add_executable(fkgames_xtea_tests
        tests/test_xtea.cpp
    )
    target_link_libraries(fkgames_xtea_tests PRIVATE fkgames_core)
    add_test(NAME fkgames_xtea_tests COMMAND fkgames_xtea_tests)
    add_executable(fkgames_stage5_tests
        tests/test_stage5.cpp
    )
    target_link_libraries(fkgames_stage5_tests PRIVATE fkgames_core)
    add_test(NAME fkgames_stage5_tests COMMAND fkgames_stage5_tests)
    add_executable(fkgames_compare_batch_tests
        tests/test_compare_batch.cpp
    )
    target_link_libraries(fkgames_compare_batch_tests PRIVATE fkgames_core)
    add_test(NAME fkgames_compare_batch_tests COMMAND fkgames_compare_batch_tests)
    add_executable(fkgames_security_tests
        tests/test_fkgames_security.cpp
    )
    add_executable(fkgames_v2_tests tests/test_fkgames_v2.cpp)
    add_executable(fkgames_v3_tests tests/test_fkgames_v3.cpp)
    target_link_libraries(fkgames_v3_tests PRIVATE fkgames_core)
    target_compile_definitions(fkgames_v3_tests PRIVATE FKGAMES_TESTING)
    add_test(NAME fkgames_v3 COMMAND fkgames_v3_tests)
    add_executable(fkgames_integrity_tests tests/test_integrity.cpp)
    target_link_libraries(fkgames_integrity_tests PRIVATE fkgames_core)
    add_test(NAME integrity COMMAND fkgames_integrity_tests)
    target_link_libraries(fkgames_v2_tests PRIVATE fkgames_core)
    add_test(NAME fkgames_v2 COMMAND fkgames_v2_tests)
    add_executable(fkgames_license_hkdf_tests tests/test_license_hkdf.cpp)
    target_link_libraries(fkgames_license_hkdf_tests PRIVATE fkgames_core)
    add_test(NAME license_hkdf COMMAND fkgames_license_hkdf_tests)

    target_link_libraries(fkgames_security_tests PRIVATE fkgames_core)
    add_test(NAME fkgames_security_tests COMMAND fkgames_security_tests)
    add_executable(fkgames_profile_tests
        tests/test_profile_skeleton.cpp
    )
    target_link_libraries(fkgames_profile_tests PRIVATE fkgames_core)
    add_test(NAME fkgames_profile_tests COMMAND fkgames_profile_tests)
endif()

# -----------------------------------------------------------------------------
# Application (Qt Widgets UI)
# -----------------------------------------------------------------------------
if(FKGAMES_BUILD_UI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui)
    # Q_OBJECT / signals-slots and resources.qrc require moc and rcc.
    # Enable only for the UI target so core/tests stay Qt-free.
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC OFF)
    add_executable(FKGamesPackStudio
        src/app/main.cpp
        src/app/Application.cpp
        src/ui/MainWindow.cpp
        src/ui/HelpCenter.cpp
        src/ui/pages/DashboardPage.cpp
        src/ui/pages/PackExplorerPage.cpp
        src/ui/pages/AnalysisPage.cpp
        src/ui/pages/UnpackPage.cpp
        src/ui/pages/PackCreatePage.cpp
        src/ui/pages/ConvertPage.cpp
        src/ui/pages/SecurityPage.cpp
        src/ui/pages/ComparePage.cpp
        src/ui/pages/BatchPage.cpp
        src/ui/pages/SettingsPage.cpp
        src/ui/pages/LogPage.cpp
        src/ui/widgets/StatusBanner.cpp
        src/ui/widgets/NavMotion.cpp
        src/ui/widgets/SplashScreen.cpp
        src/app/resources/resources.qrc
    )
    target_link_libraries(FKGamesPackStudio PRIVATE
        fkgames_core
        Qt6::Widgets
        Qt6::Core
        Qt6::Gui
    )
    target_include_directories(FKGamesPackStudio PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )
    if(WIN32)
        target_sources(FKGamesPackStudio PRIVATE src/app/FKGamesPackStudio.rc)
        set_target_properties(FKGamesPackStudio PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()
endif()

message(STATUS "FKGames Pack Studio ${PROJECT_VERSION} — v3.0.0")
