#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLayout>

#include <QTimer>
#include <QDialog>
#include <QSettings>
#include <QTranslator>
#include <QSystemTrayIcon>

#include "ModuleLangMenu.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class ModuleGeneralMasker;
class AkkoDeviceEnum;
class DialogMouse;


class DeviceEnumInfo
{
public:
    DeviceEnumInfo(){};
    ~DeviceEnumInfo(){};

    quint16 VID;
    quint16 PID;
    quint64 driverId;
    quint32 extrasId;
    quint8 deeviceType; //0 KB, 1 Mouse, 2 HP
    quint8 creator;
    quint8 connectType;
    quint8 battery;
    bool toShow;
    HWND hShowWnd;
    quint32 deviceoClor;
    quint32 lastTime;
    QString strName;
    QString strImage;
    QString strPath1;
    QString strPath2;
};

#include <QProxyStyle>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionButton>

class CustomStyle : public QProxyStyle {
public:
    CustomStyle(int borderWith=2,QColor color = QColor("#6329B6")):QProxyStyle(nullptr){
        m_borderWidth = borderWith;
        m_ringColor = color;
    }
    void drawControl(ControlElement element, const QStyleOption* option,
                     QPainter* painter, const QWidget* widget) const override
    {
        if (element == CE_RadioButton)
        {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);

            const QStyleOptionButton *opt = qstyleoption_cast<const QStyleOptionButton*>(option);
            if (!opt)
            {
                QProxyStyle::drawControl(element, option, painter, widget);
                painter->restore();
                return;
            }

            QRect rc = opt->rect;
            QRect textRect = rc.adjusted(rc.height() + 10, 0, 0, 0);

            bool isChecked = opt->state & QStyle::State_On;
            bool isHover = opt->state & QStyle::State_MouseOver;
            QColor ringColor = m_ringColor;
            if(isHover)
            {
                ringColor = QColor("#766463");
            }

            QRect iRect = rc;
            iRect.setWidth(rc.height());
            \
                QPen pen(ringColor,m_borderWidth);
            painter->setPen(pen);

            painter->setBrush(Qt::NoBrush);
            painter->drawEllipse(iRect.adjusted(2, 2, -2, -2));
            //painter->drawArc(iRect.adjusted(2, 2, -2, -2),0,360*16);

            // ========== 选中：绘制中心实心圆点 ==========
            if(isChecked)
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(ringColor);
                painter->drawEllipse(iRect.adjusted(6, 6, -6, -6));
            }

            // ========== 绘制文字 ==========
            painter->setPen(opt->palette.color(QPalette::WindowText));
            QTextOption textOpt;
            textOpt.setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
            painter->drawText(textRect, opt->text, textOpt);

            painter->restore();
            return; // 拦截原生绘制，不要调用基类
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }

private:
    QColor m_ringColor = QColor("#6329B6");
    int m_borderWidth = 2;
};




int getCurrentLang();
QString getUserDataPath(const QString &strSubPath="");
QSettings *getUserSetting();
QString getConfigPath(const QString &strSubPath="");

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    QTranslator *m_pMainTrM = nullptr;
    QTranslator *m_pMainTrA = nullptr;
    QTranslator *m_pMainTrB = nullptr;

    void enumDevice();
    void addDevice(quint16 VID, quint16 PID, quint64 driverId, const QString&path1, const QString&path2, int connectType, int creator,int extrasId=0);

protected:
    void changeEvent(QEvent *pEvt) final;
    void paintEvent(QPaintEvent *event) final;
    void keyReleaseEvent(QKeyEvent *event) final;
    void mousePressEvent(QMouseEvent *event) final;
    void mouseMoveEvent(QMouseEvent *event) final;
    void mouseReleaseEvent(QMouseEvent *event) final;
    bool eventFilter(QObject *obj, QEvent *e) final;
    void closeEvent(QCloseEvent *event) final;
    void showEvent(QShowEvent *event) final;

    bool event(QEvent *event) final;

signals:
    void enumDeiceDone();

private slots:
    void on_pushButtonExit_clicked();
    void on_pushButtonMin_clicked();

private:
    Ui::MainWindow *ui;

    ModuleLangMenu *m_pLangMenu = nullptr;
    AkkoDeviceEnum *m_Enum = nullptr;
    DialogMouse *m_pMouse = nullptr;

    bool m_bManHide = false;

    QString m_strRyExe;
    QString m_strRyName;
    QString m_strWsExe;
    QString m_strWsName;
    QString m_strByExe;
    QString m_strByName;
    QString m_strJmExe;
    QString m_strJmName;

    QLayout *m_layout = nullptr;

    QPointF m_dragPosition;
    bool m_dragging = false;
    bool m_closeShow = false;
    bool m_popupShow = false;
    bool m_bActive = true;
    bool m_bReadAll=false;
    bool m_KeyTesting=false;

    QSystemTrayIcon *trayIcon = nullptr;
    QSettings *m_pSet = nullptr;

    QTimer *m_pTmHide = nullptr;
    QDialog *m_pFloatLeft = nullptr;
    QDialog *m_pFloatRight = nullptr;
    QDialog *m_pFloatReturn = nullptr;

    int m_creator = 0;
    bool m_bEnuming=false;
    int m_showId = 0;
    QString m_showPath;
    DeviceEnumInfo *m_pActDev=nullptr;
    QList<DeviceEnumInfo *> m_tmp;

    QString m_langSet;
    QString m_langName;
    void updateDeviceInfo();
    QAction *m_act0 = nullptr;
    QAction *m_act1 = nullptr;
    QAction *m_act2 = nullptr;

    HWND m_hCurHwnd = nullptr;

    bool m_bCanReturn = true;

    void setHubSize(bool origin=true);
    void addToHub(DeviceEnumInfo *pDevInfo,int index=0);
};
#endif // MAINWINDOW_H
