#include "client_dialog.h"
#include "ui_client_dialog.h"
#include <QNetworkInterface>
#include "client_test.h"
#include <QSettings>
#include <QTimer>


class ClientDialogPrivate 
    : public QObject
    , public Ui::ClientDialog
{
    Q_OBJECT

public:
    ClientDialogPrivate() 
        : _client(new ClientTest)
        , _timer(this)
    {
        connect(_client.get(), &ClientTest::serverConnected,
            this, &ClientDialogPrivate::onServerConnected);
        connect(_client.get(), &ClientTest::serverLost,
            this, &ClientDialogPrivate::onServerLost);
        connect(_client.get(), &ClientTest::serverDisconnected, 
            this, &ClientDialogPrivate::onServerDisconnected);
        connect(&_timer, &QTimer::timeout,
            this, &ClientDialogPrivate::update);
    }

    ~ClientDialogPrivate() 
    {
        _client.reset();
    }

    void setupUi(QDialog *ClientDialog) 
    {
        Ui::ClientDialog::setupUi(ClientDialog);
        connect(connect_push_button, &QPushButton::clicked,
            this, &ClientDialogPrivate::onClientConnected);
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
        ip_address_combo_box->setCurrentText(settings.
            value("IP", ip_address_combo_box->itemText(0)).toString());
        command_port_line_edit->setText(settings.value("COMMAND_PORT", "8088").toString());
        message_port_line_edit->setText(settings.value("MESSAGE_PORT", "8089").toString());
        server_address->setText(settings.value("SERVER_IP", "").toString());
        client_info_line_edit->setText(settings.value("INFO", "").toString());

        connection_state_label->setText(tr("Offline"));
        server_info_label->setText(tr(""));
        online_time_label->setText(tr("00:00:00"));
    }

private Q_SLOTS:
    void onClientConnected() 
    {
        Q_ASSERT(nullptr != _client);

        if (connect_push_button->property("isOpen").toBool()) {
            QSettings settings;
            settings.setValue("IP", ip_address_combo_box->currentText());
            settings.setValue("COMMAND_PORT", command_port_line_edit->text());
            settings.setValue("MESSAGE_PORT", message_port_line_edit->text());
            settings.setValue("SERVER_IP", server_address->text());
            settings.setValue("INFO", client_info_line_edit->text());

            _client->setInfo(client_info_line_edit->text());
            _client->open(ip_address_combo_box->currentText(),
                server_address->text(),
                command_port_line_edit->text().toInt(),
                message_port_line_edit->text().toInt());
            connect_push_button->setProperty("isOpen", false);
            connect_push_button->setText(tr("&Close"));

            ip_address_combo_box->setEnabled(false);
            client_info_line_edit->setEnabled(false);
            message_port_line_edit->setEnabled(false);
            command_port_line_edit->setEnabled(false);
            server_address->setEnabled(false);
            _timer.start(1000);

            total_arrived_value_label->setText("0");
            total_lost_value_label->setText("0");

        }
        else {
            connect_push_button->setProperty("isOpen", true);
            connect_push_button->setText(tr("&Open"));
            _client->close();

            ip_address_combo_box->setEnabled(true);
            client_info_line_edit->setEnabled(true);
            message_port_line_edit->setEnabled(true);
            command_port_line_edit->setEnabled(true);
            server_address->setEnabled(true);
            _timer.stop();
        }
    }

    void onServerConnected(QString info_) 
    {
        connection_state_label->setText(tr("Online"));
        server_info_label->setText(info_);
    }

    void onServerLost() 
    {
        connection_state_label->setText(tr("Offline"));
        server_info_label->setText(tr(""));
        online_time_label->setText(tr("00:00:00"));
    }

    void onServerDisconnected() 
    {
        onServerLost();
    }

    void update() 
    {
        total_arrived_value_label->setText(QString::number(_client->totalArrived()));
        total_lost_value_label->setText(QString::number(_client->totalLost()));
    }

private:
    QScopedPointer<ClientTest> _client;
    QTimer _timer;
};

ClientDialog::ClientDialog(QWidget *parent)
    : QDialog(parent)
    , _dptr(new ClientDialogPrivate)
{
    _dptr->setupUi(this);
}

ClientDialog::~ClientDialog()
{
    _dptr.reset();
}

#include "client_dialog.moc"