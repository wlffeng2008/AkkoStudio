#include "FrameDeviceShow.h"
#include "ui_FrameDeviceShow.h"

#include <MainWindow.h>

#include "hidapi.h"
#include "infortechDevice.h"

#include <QScrollBar>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QTimer>
#include <QThread>
#include <QFile>
#include <QApplication>
#include <QMessageBox>
#include <MainWindow.h>

static FrameDeviceShow *s_active = nullptr;
static FrameDeviceShow *pGroup[256] = {0};

FrameDeviceShow *FrameDeviceShow::getFrameShow(int index, QWidget *parent)
{
    FrameDeviceShow *pFrame = pGroup[index];
    if (!pFrame)
    {
        pFrame = new FrameDeviceShow(parent);
        pGroup[index] = pFrame;
    }

    return pFrame;
}


bool FrameDeviceShow::HideDevieByIndex(int index)
{
    for(int i=index; i<256; i++)
    {
        if(pGroup[i]) pGroup[i]->hide();
    }
    return false;
}

FrameDeviceShow::FrameDeviceShow(QWidget *parent)
    : QFrame(parent), ui(new Ui::FrameDeviceShow)
{
    ui->setupUi(this);

    if (!s_active) s_active = this;

    setSelect(false);

    QTimer *pTMBatt = new QTimer(this);
    connect(pTMBatt,&QTimer::timeout,this,[=]{
        updateBattery();
    });

    pTMBatt->start(10000);
}

FrameDeviceShow::~FrameDeviceShow()
{
    delete ui;
}

void FrameDeviceShow::updateBattery()
{
    if(m_pDevEI->connectType == 0)
        return;

    quint32 batt = 0;
    QString strPath = m_pDevEI->strPath2;

    int nlen = 0;
    if(m_pDevEI->creator == 0)
    {
      static  char buf[120] = {0};

        hid_device *pDev = hid_open_path(strPath.toStdString().c_str());
        if(!pDev) return;

        QByteArray tmp(120, 0);

        int ntry = 0;
        while(ntry++ < 5)
        {
            tmp[1] = 0xf7;
            tmp[2] = 0x00;
            tmp[8] = 0xFF - tmp[1] - tmp[2];
            hid_send_feature_report(pDev, (quint8 *)tmp.data(), 65);
            QThread::msleep(50);
            nlen = hid_get_feature_report(pDev, (quint8 *)buf, 65);
            if(buf[6] == 1)
                break;
        }

        // tmp[1] = 0x82;
        // tmp[8] = 0xFF - tmp[1];
        // hid_send_feature_report(pDev, (quint8 *)tmp.data(), 65);
        // QThread::msleep(20);
        // nlen = hid_get_feature_report(pDev, (quint8 *)buf, 65);

        if(nlen > 0) batt = buf[2];
        hid_close(pDev);
    }

    if(m_pDevEI->creator == 1)
    {
        hid_device *pDev = hid_open_path(strPath.toStdString().c_str());
        if(!pDev) return;

        QString strCmd("04 00 00 1A 06 00 00 00");
        QByteArray cmd = QByteArray::fromHex(strCmd.toLatin1());
        int ntry = 0;
        while(ntry++ < 5)
        {
            hid_write(pDev,(quint8*)cmd.data(),cmd.size());
            QThread::msleep(30);
            quint8 buf[128] = {0};
            nlen = hid_read_timeout(pDev,buf,16,50);
            if(nlen > 0) batt = buf[8];
            if(batt<=100) break;
        }
        hid_close(pDev);
    }

    if(m_pDevEI->creator == 5)
    {
        auto serviceDevice = InfortechDevice::getInstance();
        if(serviceDevice)
        {
            auto tmp = serviceDevice->getDeviceInf();
            if(tmp != nullptr)
            batt = tmp->mouseBatterylevel;
        }
    }

    static QStringList imgPowers = {"batt-low.png","batt-25.png","batt-50.png","batt-75.png","batt-full.png"};
    quint8 level = 0;
    if(batt>20) level=1;
    if(batt>40) level=2;
    if(batt>60) level=3;
    if(batt>80) level=4;

    QString strBatt = QString(":/images/dev/") + imgPowers[level];
    QString strTip  = QString(tr("剩余电量")) +  QString(": %1%").arg(batt);

    ui->labelPower->setPixmap(QPixmap(strBatt));
    ui->labelPower->setToolTip(strTip);

    QString qss = R"(
        QToolTip {
            background-color: #F0F8FF;
            color: #333333;
            font-size: 12px;
            border-radius: 4px;
            border: 1px solid #CCCCCC;
            padding: 4px 4px;
        }
    )";

    ui->labelPower->setStyleSheet(qss);
    ui->labelPower->update();

    emit onReport(m_pDevEI,strBatt,m_typeImage,strTip,qss);
}

void FrameDeviceShow::changeEvent(QEvent *pEvt)
{
    if(pEvt->type() == QEvent::LanguageChange)
    {
        ui->retranslateUi(this);
    }

    QFrame::changeEvent(pEvt);
}

QString FrameDeviceShow::getEngishName()
{
    QString name = m_pDevEI->strName;
    name.replace("泰坦","Framer ");
    name.replace("灵动","Dash ");
    name.replace("疾风","GO ");
    name.replace("空影","Echo ");
    name.replace("无名","Model X ");
    name.replace("虫巢","Nest ");
    return name.trimmed();
}

QString FrameDeviceShow::getImageName()
{
    QString name = getEngishName();
    name.replace("TAN7","");
    name.replace("TAN8","");
    name.replace("TAN9","");

    name.replace("Ultra","");
    name.replace("Master","");
    name.replace("Pro","");

    QString strRoot = QApplication::applicationDirPath() + "/images/";

    return name.trimmed();
}

void FrameDeviceShow::setDevieInfo(DeviceEnumInfo *pDI)
{
    m_pDevEI = pDI;

    if(pDI->creator == 5)
    {
        auto serviceDevice = InfortechDevice::getInstance();
        auto extraCfg = serviceDevice->getMouseExtraInfo(pDI->strPath2.toStdString().c_str());
        if (extraCfg)
        {
            pDI->strName = "疾风TAN7 Ultra";
            if(extraCfg->mousePid == 0x48) pDI->strName = "空影TAN8 Ultra";
            if(extraCfg->mousePid == 0x47) pDI->strName = "灵动V9 Ultra";
        }
    }

    ui->labelDeviceName->setText(pDI->strName);

    QString strRoot = QApplication::applicationDirPath() + "/images/";
    QString strImg  = QString("%1.png").arg(pDI->strName);
    QFile FImg(strRoot + strImg);
    if(!FImg.exists())
        strImg.replace(' ','-');

    setImage(strRoot + strImg, pDI->deeviceType);

    ui->labelPower->setHidden(pDI->connectType == 0);
    QTimer::singleShot(2000,this,[=]{ updateBattery(); });

    static QStringList imgTypes = {"usb.png", "2.4g.png", "ble.png"};
    m_typeImage = QString(":/images/dev/") + imgTypes[pDI->connectType];
    ui->labelType->setPixmap(QPixmap(m_typeImage));
    update();

    updateLangName();
}

void FrameDeviceShow::updateLangName()
{
    QString name = m_pDevEI->strName;

    if(getCurrentLang() != 0)
    {
        name.replace("灵动Key","Ding Macro Keycap");
        name.replace("泰坦","Framer ");
        name.replace("灵动","Dash ");
        name.replace("疾风","GO ");
        name.replace("空影","Echo ");
        name.replace("无名","Model X ");
        name.replace("虫巢","Nest ");
        name.replace("破晓S9","Akko Headset S9");
    }

    ui->labelDeviceName->setText(name);
}

void FrameDeviceShow::setImage(const QString &image,int type)
{
    if (type == 0) setFixedWidth(970);
    if (type == 1) setFixedWidth(280);
    if (type == 2) setFixedWidth(280);

    m_image = image;
    QPixmap Img(image);
    int nSetW = 0;
    if (Img.isNull())
    {
        QString strDef = QApplication::applicationDirPath() + QString("/images/default%1.png").arg(type);
        Img = QPixmap(strDef);
        m_image = strDef;
    }

    if (!Img.isNull())
    {
        int imgW = Img.width();
        int imgH = Img.height();

        int nW = this->width() - 40;
        int nH = this->height() - 160;

        nH = 210;

        qreal ir = imgW * 1.0 / imgH;
        if (ir > 1)
        {
            int nSH = nW / ir;
            if(nSH > nH)
            {
                nSH = nH;
                nW  = nH * ir;
            }
            ui->labelImage->setFixedSize(nW, nSH);
            nSetW = nW+80;
        }
        else
        {
            int nSW = nH * ir;
            if(nSW > nW)
            {
                nSW = nW;
                nH = nW / ir;
            }
            ui->labelImage->setFixedSize(nSW, nH);
            nSetW = nSW+80;
        }
    }

    if(nSetW > 0)
    {
        if(nSetW < 290) nSetW = 290;
        setFixedWidth(nSetW);
    }

    m_pDevEI->strImage = m_image;
    ui->labelImage->setScaledContents(true);
    ui->labelImage->setPixmap(Img);
}

void FrameDeviceShow::setSelect(bool select)
{
    if (select)
        setStyleSheet("#FrameDeviceShow{background-color:#E0E0E0; border-radius:32px; border: 1px solid #B0B0B0;}");
    else
        setStyleSheet("#FrameDeviceShow{background-color:#F4F4F4; border-radius:32px; border: 1px solid transparent;}");

    update();
}

void simulateMouseClick(QWidget *targetWgt, QPoint pos, Qt::MouseButton button = Qt::LeftButton)
{
    QMouseEvent pressEvt(QEvent::MouseButtonPress, pos, button, button, Qt::NoModifier);
    QApplication::sendEvent(targetWgt, &pressEvt);

    QMouseEvent releaseEvt(QEvent::MouseButtonRelease, pos, button, button, Qt::NoModifier);
    QApplication::sendEvent(targetWgt, &releaseEvt);
}

bool FrameDeviceShow::event(QEvent *event)
{
    if (event->type() == QEvent::Wheel)
    {
        QWheelEvent *whe = static_cast<QWheelEvent *>(event);
        QScrollBar  *pSB = m_sa->horizontalScrollBar();
        pSB->setValue(pSB->value() + whe->angleDelta().y());
        return true;
    }

    if (event->type() == QEvent::Enter)
    {
        setSelect(true);
    }

    if (event->type() == QEvent::Leave)
    {
        setSelect(false);
    }

    if (event->type() == QEvent::MouseButtonRelease)
    {
        QMouseEvent *pME = static_cast<QMouseEvent*>(event);
        if(pME->button() == Qt::LeftButton)
        {
            QTimer::singleShot(50, this, [=]{
                emit onClicked(m_pDevEI,m_image);
                updateBattery();
            });
        }
    }

    if(event->type() == QEvent::LanguageChange)
    {
        updateLangName();
    }
    return QFrame::event(event);
}

void FrameDeviceShow::mousePressEvent(QMouseEvent *event)
{
    if (s_active)
        s_active->setSelect(false);

    s_active = this;
    setSelect();

    QFrame::mousePressEvent(event);
}
