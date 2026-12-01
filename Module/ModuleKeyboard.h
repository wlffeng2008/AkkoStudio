#ifndef MODULEKEYBOARD_H
#define MODULEKEYBOARD_H

#include <QButtonGroup>
#include <QAbstractButton>
#include <QFrame>

#include "SuperLabel.h"
#include "keyboardbutton.h"

namespace Ui {
class ModuleKeyboard;
}

class ModuleKeyboard : public QFrame
{
    Q_OBJECT

public:
    explicit ModuleKeyboard(QWidget *parent = nullptr);
    ~ModuleKeyboard();
    static void switchLayout(int bkId);

    void rebuildLayout();

    void setKeyFixMode();
    void setkeyHited(int id);
    void showFlag(bool show=true);
    void showMtFlag(bool show=true);
    void showDZFlag(bool show=true);
    void showRTFlag(bool show=true);
    void setDeathZone(quint8 hid,float top,float bottom);
    void setUpdown(quint8 hid,float up,float down);
    void setUpdownRt(quint8 hid, float up, float down, bool bRtOn);
    void setKeyEnable(const QString&objname, bool bEnable, bool bToDevice, bool bSetToAll=false);
    void setLightMode();

    void setKeyTip(const QString&objname,const QString&strTip1="",const QString&strTip2="",bool bSetToAll=true);
    void setKeyTip(quint8 hid,const QString&strTip1="",const QString&strTip2="",bool bSetToAll=true);
    void setSingleMode(bool set=true);
    void setSelectCount(int count=3);

    void setColor(quint8 hid,const QColor &color);
    void setMtColor(quint8 hid,const QColor&color);
    static void Update();

    void selectAll(bool select=true);
    int  getSelected(QList<quint8>&hids);

    void keepSpeacial();
    void setFnKeyEnable(bool enable=true);

signals:
    void onKeyClicked(const QString&text,quint8 hid);
    void onKeyChanged(quint8 hid,quint8 type,bool enable);
    void onSelect();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    bool event(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *watched,QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *pEvt) override;

private:
    Ui::ModuleKeyboard *ui;

    void setButtonEnable(QAbstractButton*btn,bool bEnable=true, bool bToDevice=true) ;
    QList<QAbstractButton*>m_disables ;
    QAbstractButton*m_curBtn = nullptr;
    KeyboardButton *getButton(int hid);

    CustomTooltip *m_Menu = nullptr;

    bool m_bFixMode = false ;
    int m_nSelectCount = 300 ;

    bool m_bSetLightMode=false;
    bool m_bSetMtMode=false;

    bool m_draging =false ;
    QPoint m_clkPt={0,0} ;
    QPoint m_nowPt={0,0} ;

    QByteArray m_data0;

    QButtonGroup *pNewGroup = nullptr;
};

#endif // MODULEKEYBOARD_H
