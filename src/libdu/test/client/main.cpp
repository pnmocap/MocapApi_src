#include <QApplication>
#include "client_dialog.h"

#include <ratio>
int main(int argc, char ** argv) 
{
    QApplication theApp(argc, argv);
    theApp.setOrganizationName("NOITOM");
    theApp.setOrganizationDomain("NOITOM");
    theApp.setApplicationName("DU-Client");
    
    ClientDialog dialog;
    dialog.exec();

    //theApp.exec();
    return 0;
}