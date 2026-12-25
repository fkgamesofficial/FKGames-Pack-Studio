#pragma once

#include <QApplication>

namespace fkgames {

class Application : public QApplication {
    Q_OBJECT
public:
    Application(int& argc, char** argv);
    bool initialize();
};

} // namespace fkgames
