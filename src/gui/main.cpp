#include "mainwindow.hpp"

#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("MusicDownloader");
    app.setApplicationVersion(MUSICDL_VERSION);

    musicdl::MainWindow window;
    window.show();
    return app.exec();
}
