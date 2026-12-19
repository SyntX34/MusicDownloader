#include "mainwindow.hpp"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName("SyntX34");
    app.setApplicationName("MusicDownloader");
    app.setApplicationVersion(MUSICDL_VERSION);

    musicdl::MainWindow window;
    bool start_minimized = false;
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == "--minimized") {
            start_minimized = true;
            break;
        }
    }
    if (start_minimized) {
        window.showMinimized();
    } else {
        window.show();
    }
    return app.exec();
}
