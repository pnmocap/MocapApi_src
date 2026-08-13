#include "ip_address_v4_edit.h"

#include <QRegExpValidator>
#include <QLabel>
#include <QLineEdit>
#include <QIntValidator>
#include <QKeyEvent>
#include <QBoxLayout>

class QWidget;
class QFocusEvent;
class QKeyEvent;

class PartialIPAddressEdit : public QLineEdit
{
    Q_OBJECT
public:
    PartialIPAddressEdit(bool last = false,
        QWidget *parent = 0);
    ~PartialIPAddressEdit(void);

    void set_nexttab_edit(QLineEdit *nexttab) { _next_tab = nexttab; }

protected:
    virtual void focusInEvent(QFocusEvent *e);
    virtual void keyPressEvent(QKeyEvent *event);

    virtual void resizeEvent(QResizeEvent *event) override;

    QSize sizeHint(void) const final;


private slots:
    void text_edited(const QString& text);

private:
    QLineEdit *_next_tab;
    QLabel *_dot_label;
};

PartialIPAddressEdit::PartialIPAddressEdit(bool last,
    QWidget *parent/* = 0*/)
    : QLineEdit(parent)
    , _dot_label(nullptr)
    , _next_tab(nullptr)
{
    this->setMaxLength(3);
    this->setFrame(false);
    this->setAlignment(Qt::AlignCenter);

    QValidator *validator = new QIntValidator(0, 255, this);
    this->setValidator(validator);

    connect(this, SIGNAL(textEdited(const QString&)), this, SLOT(text_edited(const QString&)));

    if (!last) {
        _dot_label = new QLabel(parent);
        _dot_label->setText(" .");
        _dot_label->setAlignment(Qt::AlignCenter | Qt::AlignHCenter);

        auto margins = textMargins();
        margins.setRight(6);
        setTextMargins(margins);
    }
}

PartialIPAddressEdit::~PartialIPAddressEdit(void)
{
}

void PartialIPAddressEdit::focusInEvent(QFocusEvent *e)
{
    this->selectAll();
    QLineEdit::focusInEvent(e);
}

void PartialIPAddressEdit::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Period)
    {
        if (_next_tab)
        {
            _next_tab->setFocus();
            _next_tab->selectAll();
        }
    }
    QLineEdit::keyPressEvent(event);
}

void PartialIPAddressEdit::text_edited(const QString& text)
{
    QIntValidator v(0, 255, this);
    QString ipaddr = text;
    int pos = 0;
    QValidator::State state = v.validate(ipaddr, pos);
    if (state == QValidator::Acceptable)
    {
        if (ipaddr.size() > 1)
        {
            if (ipaddr.size() == 2)
            {
                int ipnum = ipaddr.toInt();

                if (ipnum > 25)
                {
                    if (_next_tab)
                    {
                        _next_tab->setFocus();
                        _next_tab->selectAll();
                    }
                }
            }
            else
            {
                if (_next_tab)
                {
                    _next_tab->setFocus();
                    _next_tab->selectAll();
                }
            }
        }
    }
}

void PartialIPAddressEdit::resizeEvent(QResizeEvent *event) 
{
    QLineEdit::resizeEvent(event);

    if (nullptr != _dot_label) {
        auto rc = geometry();
        _dot_label->setGeometry(QRect(rc.right() - 6, 1, 
            6, rc.height() - 2));
    }
}

QSize PartialIPAddressEdit::sizeHint(void) const
{
    return minimumSizeHint();
#if 0
    auto sz = minimumSizeHint();
    QFontMetrics fm = fontMetrics();
    return QSize(sz.width() - fm.maxWidth() * 2, sz.height());
#endif
#if 0
    ensurePolished();
    QFontMetrics fm(font());
    const int iconSize = style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, this);
    const QMargins tm = d->effectiveTextMargins();
    int h = qMax(fm.height(), qMax(14, iconSize - 2)) + 2 * QLineEditPrivate::verticalMargin
        + tm.top() + tm.bottom()
        + d->topmargin + d->bottommargin;
    int w = fm.horizontalAdvance(QLatin1Char('x')) * 17 + 2 * QLineEditPrivate::horizontalMargin
        + tm.left() + tm.right()
        + d->leftmargin + d->rightmargin; // "some"
    QStyleOptionFrame opt;
    initStyleOption(&opt);
    return (style()->sizeFromContents(QStyle::CT_LineEdit, &opt, QSize(w, h).
        expandedTo(QApplication::globalStrut()), this));
#endif
}


class QIPAddressV4EditPrivate
    : public QObject 
{
    Q_OBJECT
public:
    QIPAddressV4EditPrivate(QIPAddressV4Edit * ipAddressV4Edit);

    QIPAddressV4Edit * _ipAddressV4Edit;

    QHBoxLayout * _layout;

    PartialIPAddressEdit *ip_part1_;
    PartialIPAddressEdit *ip_part2_;
    PartialIPAddressEdit *ip_part3_;
    QLineEdit *ip_part4_;

private Q_SLOTS:
    void textchangedslot(const QString& text);
    void texteditedslot(const QString &text);

private:
    
    PartialIPAddressEdit * createPartialIPAddressEdit(bool last, 
        QWidget * parent)
    {
        auto re = new PartialIPAddressEdit(last, parent);
        re->setMaximumHeight(20);
        re->setMinimumHeight(20);
        re->setGeometry(0, 0, 30, 20);
        re->setSizePolicy(QSizePolicy(QSizePolicy::Expanding,
            QSizePolicy::Fixed));
        _layout->addWidget(re);
        return re;
    }
};


QIPAddressV4EditPrivate::QIPAddressV4EditPrivate(QIPAddressV4Edit * ipAddressV4Edit)
    : QObject()
    , _ipAddressV4Edit(ipAddressV4Edit)
{
    _layout = new QHBoxLayout(ipAddressV4Edit);
    _layout->setSpacing(0);
    _layout->setContentsMargins(0, 0, 0, 0);
    ip_part1_ = createPartialIPAddressEdit(false, ipAddressV4Edit);
    
    ip_part2_ = createPartialIPAddressEdit(false, ipAddressV4Edit);
    
    ip_part3_ = createPartialIPAddressEdit(false, ipAddressV4Edit);
    
    ip_part4_ = createPartialIPAddressEdit(true, ipAddressV4Edit);
    


    QWidget::setTabOrder(ip_part1_, ip_part2_);
    QWidget::setTabOrder(ip_part2_, ip_part3_);
    QWidget::setTabOrder(ip_part3_, ip_part4_);
    ip_part1_->set_nexttab_edit(ip_part2_);
    ip_part2_->set_nexttab_edit(ip_part3_);
    ip_part3_->set_nexttab_edit(ip_part4_);


    connect(ip_part1_, SIGNAL(textChanged(const QString&)), this, SLOT(textchangedslot(const QString&)));
    connect(ip_part2_, SIGNAL(textChanged(const QString&)), this, SLOT(textchangedslot(const QString&)));
    connect(ip_part3_, SIGNAL(textChanged(const QString&)), this, SLOT(textchangedslot(const QString&)));
    connect(ip_part4_, SIGNAL(textChanged(const QString&)), this, SLOT(textchangedslot(const QString&)));

    connect(ip_part1_, SIGNAL(textEdited(const QString&)), this, SLOT(texteditedslot(const QString&)));
    connect(ip_part2_, SIGNAL(textEdited(const QString&)), this, SLOT(texteditedslot(const QString&)));
    connect(ip_part3_, SIGNAL(textEdited(const QString&)), this, SLOT(texteditedslot(const QString&)));
    connect(ip_part4_, SIGNAL(textEdited(const QString&)), this, SLOT(texteditedslot(const QString&)));
}

void QIPAddressV4EditPrivate::textchangedslot(const QString& /*text*/)
{
    QString ippart1, ippart2, ippart3, ippart4;
    ippart1 = ip_part1_->text();
    ippart2 = ip_part2_->text();
    ippart3 = ip_part3_->text();
    ippart4 = ip_part4_->text();

    QString ipaddr = QString("%1.%2.%3.%4")
        .arg(ippart1)
        .arg(ippart2)
        .arg(ippart3)
        .arg(ippart4);

    emit _ipAddressV4Edit->textchanged(ipaddr);
}

void QIPAddressV4EditPrivate::texteditedslot(const QString &/*text*/)
{
    QString ippart1, ippart2, ippart3, ippart4;
    ippart1 = ip_part1_->text();
    ippart2 = ip_part2_->text();
    ippart3 = ip_part3_->text();
    ippart4 = ip_part4_->text();

    QString ipaddr = QString("%1.%2.%3.%4")
        .arg(ippart1)
        .arg(ippart2)
        .arg(ippart3)
        .arg(ippart4);

    emit _ipAddressV4Edit->textedited(ipaddr);
}

QIPAddressV4Edit::QIPAddressV4Edit(QWidget* pParent /* = 0 */)
    : QWidget(pParent)
    , _dptr(new QIPAddressV4EditPrivate(this))
{
    

}

QIPAddressV4Edit::~QIPAddressV4Edit()
{

}

void QIPAddressV4Edit::setText(const QString &text)
{
    QString ippart1, ippart2, ippart3, ippart4;
    QString qstring_validate = text;

    // IP地址验证
    QRegExp regexp("((2[0-4]\\d|25[0-5]|[01]?\\d\\d?)\\.){3}(2[0-4]\\d|25[0-5]|[01]?\\d\\d?)");
    QRegExpValidator regexp_validator(regexp, this);
    int nPos = 0;
    QValidator::State state = regexp_validator.validate(qstring_validate, nPos);
    // IP合法
    if (state == QValidator::Acceptable)
    {
        QStringList ippartlist = text.split(".");

        int strcount = ippartlist.size();
        int index = 0;
        if (index < strcount)
        {
            ippart1 = ippartlist.at(index);
        }
        if (++index < strcount)
        {
            ippart2 = ippartlist.at(index);
        }
        if (++index < strcount)
        {
            ippart3 = ippartlist.at(index);
        }
        if (++index < strcount)
        {
            ippart4 = ippartlist.at(index);
        }
    }

    _dptr->ip_part1_->setText(ippart1);
    _dptr->ip_part2_->setText(ippart2);
    _dptr->ip_part3_->setText(ippart3);
    _dptr->ip_part4_->setText(ippart4);
}

QString QIPAddressV4Edit::text()
{
    QString ippart1, ippart2, ippart3, ippart4;
    ippart1 = _dptr->ip_part1_->text();
    ippart2 = _dptr->ip_part2_->text();
    ippart3 = _dptr->ip_part3_->text();
    ippart4 = _dptr->ip_part4_->text();

    return QString("%1.%2.%3.%4")
        .arg(ippart1)
        .arg(ippart2)
        .arg(ippart3)
        .arg(ippart4);
}

void QIPAddressV4Edit::setStyleSheet(const QString &styleSheet)
{
    _dptr->ip_part1_->setStyleSheet(styleSheet);
    _dptr->ip_part2_->setStyleSheet(styleSheet);
    _dptr->ip_part3_->setStyleSheet(styleSheet);
    _dptr->ip_part4_->setStyleSheet(styleSheet);
}

#include "ip_address_v4_edit.moc"