#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>



class MainWindowPrivate;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    QScopedPointer<MainWindowPrivate> _dptr;
};

#endif // MAIN_WINDOW_H
