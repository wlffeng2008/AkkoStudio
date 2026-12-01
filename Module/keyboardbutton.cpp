#include "keyboardbutton.h"
#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>
#include <QFrame>

keySetTooltip::keySetTooltip(QWidget *parent):QWidget(parent)
{
    setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    label1 = new QLabel(this);
    label2 = new QLabel(this);
    midLine = new QFrame(this);
    midLine->setFixedHeight(2);

    label1->setAlignment(Qt::AlignCenter);
    label2->setAlignment(Qt::AlignCenter);
    label1->setStyleSheet("QLabel{color:black;background-color:transparent;}");
    label2->setStyleSheet("QLabel{color:black;background-color:transparent; text-align:left; font: 'Consolas' 14px bold;}");
    midLine->setStyleSheet("QFrame{color:black;background-color:black;}");
    label2->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);


    QVBoxLayout *pBox = new QVBoxLayout(this);
    pBox->addWidget(label1);
    pBox->addWidget(midLine);
    pBox->addWidget(label2);
    pBox->setContentsMargins(10,8,10,16);
    pBox->setSpacing(4);
}

void keySetTooltip::setText1(const QString&text)
{
    if(label1)
    {
        label1->setText(text);
        label1->adjustSize();
    }
}

void keySetTooltip::setText2(const QString&text)
{
    if(label2)
    {
        QFont mono("Consolas",18);
        mono.setStyleHint(QFont::Monospace);
        mono.setBold(true);
        label2->setFont(mono);
        label2->setText(text);
        label2->adjustSize();        
    }
}

void keySetTooltip::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    QRect rect = this->rect();

    painter.setPen(0xD8BDFF);
    painter.setBrush(QColor("#F0D0D0D0"));
    painter.drawRoundedRect(rect.adjusted(0,0,0,-12),12,12);

    QRect triRC = this->rect();
    triRC.setTop(triRC.bottom()-10);
    int nImgX = rect.center().x();
    int nTriLen = 14;
    QPolygonF triangle;
    triangle<<QPoint(nImgX,triRC.top());
    triangle<<QPoint(nImgX+nTriLen,triRC.top());
    triangle<<QPoint(nImgX+nTriLen/2,triRC.top() + nTriLen/2 * sqrt(3));
    painter.drawPolygon(triangle);

    painter.setBrush(0xA0FAF7FF);
    painter.setPen(0xA0FAF7FF);
    painter.drawLine(QPoint(nImgX,triRC.top()),QPoint(nImgX+nTriLen,triRC.top()));
    painter.fillRect(nImgX,triRC.top()-2,nTriLen,3,0xA0FAF7FF);

    painter.setBrush(Qt::black);
    painter.setPen(Qt::black);
    //painter.drawLine(rect.left()+10,rect.center().y()-5,rect.right()-10,rect.center().y()-5);
}

//----------------------------------------

KeyboardButton::KeyboardButton(QWidget *parent):QPushButton(parent)
{
    QTimer::singleShot(300,this,[=]{ setTipText(); });
}

static QString strBasic(R"(
    QPushButton {
            color: black;
            border: 1px solid #EAEAEA;
            background-color: #FBFBFB;
            border-radius:14px;
            padding: 0px 0px;
            outline: none;
            font-weight: 600;
            [==set==]
        }

    QPushButton:hover    { background-color: #D8D8D8; border: 1px solid #EAEAEA;}
    QPushButton:pressed  { background-color: #D8D8D8; color: white; }
    QPushButton:checked  { background-color: #3F3F3F; color: white; }
    QPushButton:disabled { background-color: #EAEAEA; color: gray; }
)");

static QString strSetTip(R"(
    QPushButton {
            color: black;
            border: 1px solid #D8BDFF;
            background-color: #FAF7FF;
            border-radius:14px;
            padding: 0px 0px;
            outline: none;
            font-weight:600;
            [==set==]
        }

    QPushButton:hover    { background-color: #D8D8D8; border: 1px solid #EAEAEA;}
    QPushButton:pressed  { background-color: #D8D8D8; color: white; }
    QPushButton:checked  { background-color: #D8BDFF; color: white; }
    QPushButton:disabled { background-color: #EAEAEA; color: gray; }
)");

static QString strVolP(R"(
    min-width:14px;
    max-width:14px;
    border-radius: 0px;
    border-top-left-radius: 14px;
    border-bottom-left-radius: 14px;
)");

static QString strVolM(R"(
    min-width:14px;
    max-width:14px;
    border-radius: 0px;
    border-top-right-radius: 14px;
    border-bottom-right-radius: 14px;
)");

static QString strVolF(R"(
    min-width:14px;
    max-width:14px;
    border-radius: 0px;
)");

bool KeyboardButton::hasTip()
{
    return  (m_tip != nullptr);
}

static bool bRoundAudioButton = false;

void KeyboardButton::setRoundButton(bool bSet)
{
    bRoundAudioButton = bSet;
}

void KeyboardButton::setTipText(const QString&strText1,const QString&strText2)
{
    QString strStyle = strBasic;
    QString strName=objectName();
    QString strSet("");

    if(bRoundAudioButton)
    {
        if(strName.contains("_Hid233")) strSet = strVolP;
        if(strName.contains("_Hid234")) strSet = strVolM;
        if(strName.contains("_Hid235")) strSet = strVolF;
    }

    if(strText1.isEmpty() || strText2.isEmpty())
    {
        strStyle.replace("[==set==]",strSet);
        setStyleSheet(strStyle);
        if(m_tip) delete m_tip;
        m_tip = nullptr;
        return;
    }

    if(!m_tip) m_tip = new keySetTooltip(this);

    m_tip->setText1(strText1);
    m_tip->setText2(strText2);

    strStyle = strSetTip;
    strStyle.replace("[==set==]",strSet);
    setStyleSheet(strStyle);
}

bool KeyboardButton::event(QEvent *event)
{
    switch (event->type())
    {
    case QEvent::Enter:
    {
        if(m_tip)
        {
            if(m_firstShow)
            {
                m_tip->show();
                m_tip->hide();
                m_firstShow=false;
            }

            QPoint pos = parentWidget()->mapToGlobal( mapToParent( QPoint(rect().center().x()-m_tip->width()/2-5,rect().top()-m_tip->height())));
            m_tip->move(pos);
            m_tip->updateGeometry();
            m_tip->update() ;
            m_tip->repaint() ;
            m_tip->show();
        }
    }
        break;

    case QEvent::Leave:
        if(m_tip)
        {
            m_tip->hide();
        }
        break;

    default:
        break;
    }

    return QPushButton::event(event);
}

void KeyboardButton::setMtFlag(const QColor &color)
{
    m_mtColor = color;
    showFlag(1);
}

void KeyboardButton::showFlag(quint8 flag)
{
    m_showFlag = flag;
    if(!flag) return;

    if(flag == 1)
    {
        QString strColor = QString::asprintf("#%02X%02X%02X",m_mtColor.blue(),m_mtColor.green(),m_mtColor.red());

        QString strStyle = QString(R"(
        QPushButton {
                color: %1;
                border: 2px solid %2;
                background-color: #FBFBFB;
                padding: 0px 0px;
                font-size: 14px;
            }
        )").arg(strColor,strColor);
        setStyleSheet(strStyle);
    }

    update();
}

void KeyboardButton::setDeathZone(float top,float bottom)
{
    m_showFlag = 2;
    m_strTop.clear();
    m_strBtm.clear();

    if(top != 0 && bottom != 0.3f)
    {
        m_strTop = QString::asprintf("%.2f",top);
        m_strBtm = QString::asprintf("%.3f",bottom);
    }
    update();
}

void KeyboardButton::setKeyPress(float up,float down)
{
    m_showFlag = 3;
    m_strUp = QString::asprintf("%.3f",up);
    m_strDown = QString::asprintf("%.3f",down);

    if(down + up == 4)
    {
        m_strUp.clear();
        m_strDown.clear();
    }
    update();
}

void KeyboardButton::setKeyPressRt(float up, float down, bool bRtOn)
{
    m_showFlag = 3;
    m_bRtOn = bRtOn;
    m_strRtUp = QString::asprintf("%.3f",up);
    m_strRtDown = QString::asprintf("%.3f",down);
    if(down + up == 4)
    {
        m_strRtUp.clear();
        m_strRtDown.clear();
    }
    update();
}

void KeyboardButton::setColor(QColor color)
{
    m_color = color;
    m_colorMode=true;
    update();
}

void KeyboardButton::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    painter.setBrush(Qt::white);
    painter.setPen(0xEAEAEA);

    QFont font = painter.font();
    font.setBold(true);
    painter.setFont(font);
    QString strTxt=text().trimmed().replace("&&","&");
    if(objectName() == "pushButton_Hid082") strTxt="↑";
    if(objectName() == "pushButton_Hid081") strTxt="↓";
    if(objectName() == "pushButton_Hid080") strTxt="←";
    if(objectName() == "pushButton_Hid079") strTxt="→";

    //painter.drawRoundedRect(rect(),14,14);
    //painter.setPen(Qt::black);
    //painter.drawText(rect(),Qt::AlignCenter,strTxt);

    int nW = rect().width();
    int nH = rect().height();

    if(m_colorMode)
    {
        m_color.setAlpha(160);
        painter.setBrush(m_color);
        painter.setPen(Qt::white);
        painter.drawRoundedRect(rect(),14,14);
        painter.drawText(rect(),Qt::AlignCenter,strTxt);
        return;
    }

    /*if(m_showMtFlag)
    {
        painter.setBrush(Qt::NoBrush);
        QPen mtPen(m_mtColor,1.2,Qt::SolidLine,Qt::RoundCap);
        mtPen.setCosmetic(true);
        painter.setPen(mtPen);
        painter.fillRect(rect(), Qt::white);
        painter.drawRoundedRect(rect(),14,14);
        painter.drawText(rect(),Qt::AlignCenter,strTxt);
        return;
    }*/

    if(m_showFlag == 2)
    {
        QPushButton::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        font = painter.font();
        font.setBold(false);
        font.setPixelSize(9);
        painter.setFont(font);
        painter.setPen(Qt::magenta);
        painter.drawText(rect().adjusted(0,0,0,-nH/2-4),Qt::AlignCenter,m_strTop);
        painter.setPen(Qt::darkCyan);
        painter.drawText(rect().adjusted(0,nH/2+4,0,0),Qt::AlignCenter,m_strBtm);
        return;
    }

    if(m_showFlag == 3)
    {
        QPushButton::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        font = painter.font();
        font.setBold(false);
        font.setPixelSize(9);
        painter.setFont(font);
        painter.setPen(Qt::magenta);
        painter.drawText(rect().adjusted(0,nH/2+4,0,0),Qt::AlignLeft,m_strUp);
        painter.setPen(Qt::darkCyan);
        if(m_bRtOn)
        {
            painter.drawText(rect().adjusted(0,0,0,-nH/2-4),Qt::AlignRight,m_strRtUp);
            painter.drawText(rect().adjusted(0,nH/2+4,0,0),Qt::AlignRight,m_strRtDown);
        }
        else
        {
            painter.drawText(rect().adjusted(0,nH/2+4,0,0),Qt::AlignRight,m_strDown);

        }
        return;
    }

    QPushButton::paintEvent(event);
}
