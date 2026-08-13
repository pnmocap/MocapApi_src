#include <QApplication>
#include "main_window.h"

int main(int argc, char ** argv) 
{
    QApplication theApp(argc, argv);
    theApp.setOrganizationName("NOITOM");
    theApp.setOrganizationDomain("NOITOM");
    theApp.setApplicationName("DU-Server");
    
    QScopedPointer<MainWindow> mainWindow(new MainWindow);

    mainWindow->show();

    theApp.exec();

    mainWindow.reset();
    return 0;
}