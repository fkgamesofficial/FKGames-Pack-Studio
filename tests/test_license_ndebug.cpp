// Compile with -DNDEBUG to verify FK-TEST is rejected in Release.
#include "security/license/LicenseGate.h"
#include <iostream>

int main() {
    using namespace fkgames::security;
    LicenseGate::instance().clear();
#ifdef NDEBUG
    std::string err;
    bool ok = LicenseGate::instance().activateLocalStub("FK-TEST-DEVKEY123", &err);
    if (ok || LicenseGate::instance().isAuthorized()) {
        std::cerr << "FAIL: FK-TEST accepted in Release\n";
        return 1;
    }
    std::cout << "PASS: FK-TEST rejected in Release (" << err << ")\n";
    return 0;
#else
    std::cout << "SKIP: not built with NDEBUG\n";
    return 0;
#endif
}
