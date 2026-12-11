#include "mainwindow.h"
#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    app.setApplicationName("QBadDiskRaid");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("BadDiskRaid");
    
    MainWindow window;
    window.show();
    
    return app.exec();
}
