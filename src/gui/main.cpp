#include "mainwindow.hpp"

#include <QApplication>
#include <QFont>

int main(int argc, char* argv[]) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#else
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);
    app.setOrganizationName("SyntX34");
    app.setApplicationName("MusicDownloader");
    app.setApplicationVersion(MUSICDL_VERSION);

    QFont f = app.font();
    f.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(f);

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
