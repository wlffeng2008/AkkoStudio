#include "ModuleKeyboard.h"
#include "qdialog.h"
#include "ui_ModuleKeyboard.h"

#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "MainWindow.h"
#include "keyboardbutton.h"
#include "DialogDeviceConnect.h"

static QList<ModuleKeyboard*>s_kbInstance;

static QString s_kbLayoutJson;

void ModuleKeyboard::switchLayout(int bkId)
{
    s_kbLayoutJson = getConfigPath() + QString::asprintf("/keyboard-layout-%04d.json",bkId);
    for (auto mkb: s_kbInstance)
        mkb->rebuildLayout();
}

void ModuleKeyboard::rebuildLayout()
{
    QString strDFile(s_kbLayoutJson);
    QFile DFile(strDFile);
    if (!DFile.open(QIODevice::ReadOnly))
    {
        qDebug() << DFile.errorString() << strDFile;
        return;
    }

    QByteArray data = DFile.readAll();
    DFile.close();

    {
        auto list = findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
        for (auto w: list)
        {
            if(w->objectName().contains("pushButton"))
            {
                w->hide();
                w->setObjectName("xxx");
                w->deleteLater();
            }
        }
    }

    int nX1 = 10000;
    int nY1 = 10000;
    int nX2 = -10000;
    int nY2 = -10000;

    QJsonDocument jDoc(QJsonDocument::fromJson(data));
    if(jDoc.isObject())
    {
        QJsonObject jRoot = jDoc.object();
        if(!jRoot["version"].isNull())
        {
            QJsonObject jVer  = jRoot["version"].toObject();
            QJsonArray jItems = jRoot["items"].toArray();

            KeyboardButton::setRoundButton(jVer["volroundbtn"].toBool());

            for(int i=0; i<jItems.count(); i++)
            {
                QJsonObject jObj = jItems[i].toObject();
                KeyboardButton *btn = new KeyboardButton(this);
                btn->setObjectName(QString::asprintf("pushButton_Hid%03d",jObj["hid"].toInt()));
                QString text(jObj["text"].toString());
                text.replace("\\n","\n");
                text.replace("\\\"","\"");
                text.replace("&","&&");
                btn->setText(text);
                btn->setVisible(true);

                int x = jObj["x"].toInt();
                int y = jObj["y"].toInt();
                int w = jObj["w"].toInt();
                int h = jObj["h"].toInt();
                int rx= x+w;
                int ry= y+h;

                if(nX1 > x) nX1 = x;
                if(nY1 > y) nY1 = y;

                if(nX2 < rx) nX2 = rx;
                if(nY2 < ry) nY2 = ry;

                btn->setGeometry(QRect(x,y,w,h));
            }
        }
    }

    int nWidth = nX1+nX2;

    setFixedWidth(nWidth);

    ui->frameFlag->setGeometry(QRect(0,height()-42,nWidth,32));

    if(!pNewGroup) delete pNewGroup;

    pNewGroup = new QButtonGroup();
    for(int i=0; i<255; i++)
    {
        QString strName = QString::asprintf("pushButton_Hid%03d",i);
        KeyboardButton *btn = findChild<KeyboardButton*>(strName);
        if(!btn) continue;
        btn->setCheckable(false);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setCursor(Qt::PointingHandCursor);
        pNewGroup->addButton(btn,i);
    }

    pNewGroup->setExclusive(false);

    connect(pNewGroup,&QButtonGroup::idClicked, this, [=](int id){
        if(m_nSelectCount>1)
        {
            auto btns = pNewGroup->buttons();
            int nChecked = 0;
            for(QAbstractButton*btn:btns)
            {
                if(nChecked >= m_nSelectCount)
                {
                    btn->setChecked(false);
                    continue;
                }

                if(btn->isChecked())
                    nChecked++;
            }
        }

        auto btn = pNewGroup->button(id);
        emit onKeyClicked(btn->text(),btn->objectName().right(3).toUInt());
        emit onSelect();
    });
}

ModuleKeyboard::ModuleKeyboard(QWidget *parent)
    : QFrame(parent)
    , ui(new Ui::ModuleKeyboard)
{
    ui->setupUi(this);

    setMinimumHeight(400);
    setMinimumWidth(960);

    QTimer::singleShot(500,this,[=]{
        s_kbLayoutJson =  getConfigPath() + "/keyboard-layout-3039.json";
        rebuildLayout();
    });

    m_Menu = new CustomTooltip();
    m_Menu->setTextStyle("QLabel { color: red; }");

    connect(m_Menu,&CustomTooltip::onClicked,this,[=]{
        setButtonEnable(m_curBtn,!m_curBtn->isEnabled(),true);
    });

    s_kbInstance.push_back(this);
}

KeyboardButton *ModuleKeyboard::getButton(int hid)
{
   return findChild<KeyboardButton*>(QString::asprintf("pushButton_Hid%03d",hid), Qt::FindDirectChildrenOnly);
}

void ModuleKeyboard::selectAll(bool select)
{
    if(!pNewGroup) return;
    auto btns = pNewGroup->buttons();
    for(auto btn:btns)
    {
        btn->setChecked(select);
    }
    emit onSelect();
}

int ModuleKeyboard::getSelected(QList<quint8>&hids)
{
    if(!pNewGroup) return 0;
    hids.clear();
    auto btns = pNewGroup->buttons();
    for(auto btn:btns)
    {
        if(btn->isChecked())
        {
            hids.push_back(btn->objectName().right(3).toUInt());
        }
    }

    return hids.count();
}

void ModuleKeyboard::setButtonEnable(QAbstractButton*btn, bool bEnable, bool bToDevice)
{
    KeyboardButton * tkb = static_cast<KeyboardButton *>(btn);
    if(bEnable)
    {
        btn->removeEventFilter(this);
        m_disables.removeAll(btn);
        btn->setEnabled(true);
    }
    else
    {
        if(!tkb->hasTip())
        {
            btn->setEnabled(false);
            btn->installEventFilter(this);
            m_disables.push_back(btn);
        }

        btn->setChecked(false);
        tkb->setTipText();
    }

    setKeyEnable(btn->objectName(),btn->isEnabled(),bToDevice,true);
}

ModuleKeyboard::~ModuleKeyboard()
{
    s_kbInstance.removeAll(this);
    delete ui;
}

void ModuleKeyboard::setFnKeyEnable(bool enable)
{
    auto btn = getButton(0);
    if(btn) btn->setEnabled(enable);
}

void ModuleKeyboard::keepSpeacial()
{
    return;
    KeyboardButton *btn1 = getButton(233);
    KeyboardButton *btn2 = getButton(234);
    KeyboardButton *btn3 = getButton(235);
    if(!btn1) return;
    if(!btn2) return;
    if(!btn3) return;

    if(m_bSetLightMode || m_bSetMtMode || m_bFixMode)
    {
        btn1->hide();
        btn2->hide();
        btn3->hide();
    }
    else
    {
        btn1->show();
        btn2->show();
        btn3->show();
    }
}

void ModuleKeyboard::showEvent(QShowEvent *event)
{
    keepSpeacial();
}

void ModuleKeyboard::setLightMode()
{
    if(!pNewGroup) return;
    m_bSetLightMode=true;

    const QList<QAbstractButton*>btns = pNewGroup->buttons();
    for(QAbstractButton*btn:btns)
    {
        KeyboardButton *pKb = (KeyboardButton *)btn;
        pKb->setTipText();
        pKb->setCheckable(true);
    }
    keepSpeacial();
    auto btn = getButton(0);
    if(btn) btn->setEnabled(true);
}

void ModuleKeyboard::setSelectCount(int count)
{
    m_nSelectCount = count;
    if(pNewGroup) pNewGroup->setExclusive(false);
}

void ModuleKeyboard::setSingleMode(bool set)
{
    if(pNewGroup) pNewGroup->setExclusive(set);
}

void ModuleKeyboard::keyPressEvent(QKeyEvent *event)
{
    //qDebug() << "ModuleKeyboard::keyPressEvent" << event->nativeVirtualKey();
    QFrame::keyPressEvent(event);
}

void ModuleKeyboard::showFlag(bool show)
{
    ui->frameFlag->setVisible(show);
}

void ModuleKeyboard::showMtFlag(bool show)
{
    if(!pNewGroup) return;
    m_bSetMtMode=true;
    const QList<QAbstractButton*>btns = pNewGroup->buttons();
    for(QAbstractButton*btn:btns)
    {
        btn->setCheckable(true);
        (static_cast<KeyboardButton *>(btn))->setTipText();
        (static_cast<KeyboardButton *>(btn))->showFlag(show?1:0);
    }
    showFlag(!show);
    keepSpeacial();
}

void ModuleKeyboard::showDZFlag(bool show)
{
    if(!pNewGroup) return;
    m_bSetMtMode=true;
    const QList<QAbstractButton*>btns = pNewGroup->buttons();
    for(QAbstractButton*btn:btns)
    {
        btn->setCheckable(true);
        (static_cast<KeyboardButton *>(btn))->setTipText();
        (static_cast<KeyboardButton *>(btn))->showFlag(show?2:0);
    }
    showFlag(true);
    keepSpeacial();
}

void ModuleKeyboard::showRTFlag(bool show)
{
    if(!pNewGroup) return;
    const QList<QAbstractButton*>btns = pNewGroup->buttons();
    for(QAbstractButton*btn:btns)
    {
        btn->setCheckable(true);
        (static_cast<KeyboardButton *>(btn))->setTipText();
        (static_cast<KeyboardButton *>(btn))->showFlag(show?3:0);
    }
    showFlag(true);
}

void ModuleKeyboard::setDeathZone(quint8 hid,float top,float bottom)
{
    auto btn = getButton(hid);
    if(btn)
    {
        btn->setDeathZone(top,bottom);
    }
}

void ModuleKeyboard::setUpdown(quint8 hid,float up,float down)
{
    auto btn = getButton(hid);
    if(btn)
    {
        btn->setKeyPress(up,down);
    }
}

void ModuleKeyboard::setUpdownRt(quint8 hid,float up,float down,bool bRtOn)
{
    auto btn = getButton(hid);
    {
        btn->setKeyPressRt(up,down,bRtOn);
    }
}

void ModuleKeyboard::setColor(quint8 hid, const QColor &color)
{
    if(!pNewGroup) return;

    if(hid == 0xFF)
    {
        auto btns = pNewGroup->buttons();
        for(auto btn:btns)
        {
            //btn->setCheckable(true);
            (static_cast<KeyboardButton *>(btn))->setColor(color);
        }
        return;
    }

    QPushButton *btn = getButton(hid);
    if(btn)
    {
        static_cast<KeyboardButton *>(btn)->setColor(color);
    }
}

void ModuleKeyboard::setMtColor(quint8 hid, const QColor &color)
{
    auto btn = getButton(hid);
    if(btn)
    {
        btn->setMtFlag(color);
    }
}

void ModuleKeyboard::setKeyTip(quint8 hid, const QString&strTip1, const QString&strTip2, bool bSetToAll)
{
    QString strName = QString::asprintf("pushButton_Hid%03d",hid);
    setKeyTip(strName,strTip1,strTip2,bSetToAll);
}

void ModuleKeyboard::setKeyTip(const QString&objname,const QString&strTip1,const QString&strTip2,bool bSetToAll)
{
    if(m_bFixMode     ) return;
    if(m_bSetLightMode) return;
    if(m_bSetMtMode   ) return;

    QPushButton *btn = findChild<QPushButton*>(objname);
    if(btn)
    {
        if(strTip1 == "DISABLED")
        {
            btn->setDisabled(true);
            setButtonEnable(btn,false,false);
        }
        else
        {
            btn->setDisabled(false);
            static_cast<KeyboardButton *>(btn)->setTipText(strTip1, strTip2);
        }
    }

    if(!bSetToAll) return;

    for(ModuleKeyboard*pkb:s_kbInstance)
        pkb->setKeyTip(objname, strTip1, strTip2, false);
}

void ModuleKeyboard::setKeyEnable(const QString&objname, bool bEnable, bool bToDevice, bool bSetToAll)
{
    if(m_bFixMode     ) return;
    if(m_bSetLightMode) return;
    if(m_bSetMtMode   ) return;

    QPushButton *btn = findChild<QPushButton*>(objname);
    if(btn) btn->setEnabled(bEnable);

    if(!bSetToAll) return;
    quint8 hid = objname.right(3).toInt();
    DialogDeviceConnect *pCnn = DialogDeviceConnect::instance();
    quint8 type = pCnn->getKeyType(hid);
    if(bToDevice)
    {
        pCnn->restKey(hid);
        emit onKeyChanged(hid,type,bEnable);
        if(type == 7)
        {
            quint8 index=::getIndex(hid);
            quint8 snapKid=pCnn->getSnapkey(index);
            pCnn->send65Cmd(0x07,snapKid,0,true);
            KeyboardButton *btn = getButton(snapKid);
            btn->setTipText();
        }
        pCnn->enableKey(hid,bEnable);
    }

    for(ModuleKeyboard*pkb:s_kbInstance)
        pkb->setKeyEnable(objname,bEnable,false,false);
}

void ModuleKeyboard::setkeyHited(int id)
{
    int nCode = id ;
    if(nCode == 0)
        nCode = 0x81;

    QPushButton *btn = getButton(id);
    if(btn)
    {
        btn->setStyleSheet(R"(
            QPushButton:disabled { background-color: #FF9052; color: white; }
        )") ;
    }
}

void ModuleKeyboard::setKeyFixMode()
{
    ui->frameFlag->hide();

    if(!pNewGroup) return;
    QTimer::singleShot(10,this,[=]{
        m_bFixMode = true;
        const QList<QAbstractButton*>btns = pNewGroup->buttons();
        for(QAbstractButton*btn:btns)
        {
            btn->setEnabled(false);
        }
        update();
    });
}

void ModuleKeyboard::paintEvent(QPaintEvent *event)
{
    QFrame::paintEvent(event);

    if(m_draging && !m_bFixMode)
    {
        QPainter painter(this);
        QRect rect(m_clkPt,m_nowPt);

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QBrush(Qt::blue),2,Qt::DashLine));
        painter.drawRect(rect);
    }
}

bool ModuleKeyboard::event(QEvent *event)
{
    if(event->type() == QEvent::MouseButtonRelease)
    {
        m_draging = false;
        auto pME = static_cast<QMouseEvent *>(event);
        if(pME->button() == Qt::RightButton && m_Menu && pNewGroup)
        {
            QPoint clkPt = mapFromGlobal(cursor().pos());
            auto btns = pNewGroup->buttons();
            for(auto btn:btns)
            {
                if(btn->geometry().contains(clkPt))
                {
                    m_curBtn = btn;
                    m_Menu->setText(static_cast<KeyboardButton *>(btn)->hasTip()?tr("清除设置"):tr("禁用按键")) ;
                    QPoint pos = btn->mapToGlobal(QPoint(btn->width()+5,(btn->height() - m_Menu->height())/2));
                    m_Menu->move(pos);
                    m_Menu->show();
                    break;
                }
            }
        }
        update();
    }

    return QFrame::event(event);
}

bool ModuleKeyboard::eventFilter(QObject *watched,QEvent *event)
{
    if(event->type() == QEvent::MouseButtonRelease)
    {
        auto pME = static_cast<QMouseEvent *>(event) ;
        if(pME->button() == Qt::RightButton && m_Menu)
        {
            for(QAbstractButton*btn:m_disables)
            {
                if(btn == watched)
                {
                    m_curBtn = btn;
                    m_Menu->setText(tr("取消禁用")) ;
                    QPoint pos = btn->mapToGlobal(QPoint(btn->width()+5,(btn->height() - m_Menu->height())/2));
                    m_Menu->move(pos);
                    m_Menu->show();
                    break;
                }
            }
            update();
        }
    }
    return QFrame::eventFilter(watched,event);
}

void ModuleKeyboard::mousePressEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton && !m_bFixMode)
    {
        m_clkPt = event->pos();
        m_nowPt = event->pos();
        m_draging=true;
        update();
    }
    QFrame::mousePressEvent(event);
}

void ModuleKeyboard::mouseMoveEvent(QMouseEvent *event)
{
    if(m_draging && m_clkPt.x()>0 && pNewGroup)
    {
        m_nowPt = event->pos() ;
        QRect rect(m_clkPt,m_nowPt);

        const QList<QAbstractButton*>btns = pNewGroup->buttons();
        for(QAbstractButton*btn:btns)
        {
            if(!btn->isVisible()) continue;
            if(!btn->isEnabled()) continue;

            QRect btnRc = btn->rect();
            btn->setChecked(
                rect.contains( btn->mapToParent(btnRc.topLeft()    )) ||
                rect.contains( btn->mapToParent(btnRc.topRight()   )) ||
                rect.contains( btn->mapToParent(btnRc.bottomLeft() )) ||
                rect.contains( btn->mapToParent(btnRc.bottomRight()))
                );
        }

        update();
        emit onSelect();
    }

    QFrame::mouseMoveEvent(event);
}

void ModuleKeyboard::mouseReleaseEvent(QMouseEvent *event)
{
    m_draging = false;
    m_clkPt = event->pos();
    update();

    QFrame::mouseReleaseEvent(event);
}

void ModuleKeyboard::changeEvent(QEvent *pEvt)
{
    if(pEvt->type() == QEvent::LanguageChange)
    {
        ui->retranslateUi(this);
    }

    QFrame::changeEvent(pEvt);
}