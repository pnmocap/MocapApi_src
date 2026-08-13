#include "main_window.h"
#include "ui_main_window.h"
#include "server_test.h"
#include <QDebug>
#include <QNetworkInterface> 
#include <QSettings>

class MainWindowPrivate 
    : public QObject
    , public Ui::MainWindow
{
    Q_OBJECT
public:
    MainWindowPrivate();

    ~MainWindowPrivate();

    void setupUi(QMainWindow *MainWindow);

private:
    QScopedPointer<ServerTest> _server;

private Q_SLOTS:
    void open();
    void onClientConnected(ClientRef clientRef);
    void onClientDisconnected(ClientRef clientRef);
    void onClientLost(ClientRef clientRef);
};

MainWindowPrivate::MainWindowPrivate() 
    : _server(new ServerTest(this))
{
    connect(_server.get(), &ServerTest::clientConnected,
        this, &MainWindowPrivate::onClientConnected);
    connect(_server.get(), &ServerTest::clientDisconnected,
        this, &MainWindowPrivate::onClientDisconnected);
    connect(_server.get(), &ServerTest::clientLost,
        this, &MainWindowPrivate::onClientLost);
}

MainWindowPrivate::~MainWindowPrivate() 
{
    _server.reset();
}

void MainWindowPrivate::setupUi(QMainWindow *MainWindow) 
{
    Ui::MainWindow::setupUi(MainWindow);

    clients_table_widget->setColumnCount(2);
    clients_table_widget->setHorizontalHeaderLabels({tr("ADDRESS"), tr("INFO")});

    connect(connect_push_button, &QPushButton::clicked, 
        this, &MainWindowPrivate::open);
    connect_push_button->setProperty("isOpen", true);

    multicast_address->setText("224.0.0.222");
    multicast_address->setEnabled(false);
    connection_type_combobox->addItem(tr("CONNECTION_TYPE"));
    connection_type_combobox->setEnabled(false);
    for (auto addr : QNetworkInterface::allAddresses()) {
        if (addr.protocol() == QAbstractSocket::IPv4Protocol) {
            ip_address_combo_box->addItem(addr.toString());
        }
    }
    QSettings settings;
    auto ip = settings.value("IP", ip_address_combo_box->itemText(0)).toString();
    ip_address_combo_box->setCurrentText(ip);
    command_port_line_edit->setText(settings.value("COMMAND_PORT", 8088).toString());
    message_port_line_edit->setText(settings.value("MESSAGE_PORT", 8089).toString());
    info_line_edit->setText(settings.value("INFO", "").toString());
}

void MainWindowPrivate::open() 
{
    Q_ASSERT(nullptr != _server);
    if (connect_push_button->property("isOpen").toBool()) {
        QSettings settings;
        settings.setValue("IP", ip_address_combo_box->currentText());
        settings.setValue("COMMAND_PORT", command_port_line_edit->text());
        settings.setValue("MESSAGE_PORT", message_port_line_edit->text());
        settings.setValue("INFO", info_line_edit->text());
        _server->setInfo(info_line_edit->text());
        _server->open(ip_address_combo_box->currentText(),
            command_port_line_edit->text().toInt(),
            message_port_line_edit->text().toInt());

        connect_push_button->setProperty("isOpen", false);
        connect_push_button->setText("&Close");
        ip_address_combo_box->setEnabled(false);
        command_port_line_edit->setEnabled(false);
        message_port_line_edit->setEnabled(false);
        info_line_edit->setEnabled(false);
    }
    else {
        _server->close();
        ip_address_combo_box->setEnabled(true);
        command_port_line_edit->setEnabled(true);
        message_port_line_edit->setEnabled(true);
        info_line_edit->setEnabled(true);

        connect_push_button->setProperty("isOpen", true);
        connect_push_button->setText("&Open");
    }
}

void MainWindowPrivate::onClientConnected(ClientRef clientRef) 
{
    auto rowIndex = clients_table_widget->rowCount();
    clients_table_widget->insertRow(rowIndex);
    clients_table_widget->setItem(rowIndex, 0, new QTableWidgetItem(clientRef.address()));
    clients_table_widget->setItem(rowIndex, 1, new QTableWidgetItem(clientRef.info()));
}

void MainWindowPrivate::onClientDisconnected(ClientRef clientRef) 
{
    // Brian.Wang todo [29/10/2020] 
    Q_ASSERT(false);
}

void MainWindowPrivate::onClientLost(ClientRef clientRef) 
{
    // Brian.Wang todo [29/10/2020] 
    Q_ASSERT(false);
}

MainWindow::MainWindow(QWidget *parent) 
    : QMainWindow(parent)
    , _dptr(new MainWindowPrivate)
{
    _dptr->setupUi(this);
}

MainWindow::~MainWindow()
{}

#include "main_window.moc"
