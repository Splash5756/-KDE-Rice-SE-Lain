#include "ThemeManagerWindow.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("App.Splashy.ThemeManager"));
    app.setOrganizationName(QStringLiteral("Splashy"));

    ThemeManagerWindow win;
    win.show();
    return app.exec();
}
