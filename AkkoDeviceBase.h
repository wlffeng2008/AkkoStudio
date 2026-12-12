#ifndef AKKODEVICEBASE_H
#define AKKODEVICEBASE_H

#include <QObject>
#include <QWidget>

quint64 getIntVal(const QString&val);
void stringToInt(const QString&value,QList<quint64>&retList);

class AkkoDeviceBase : public QWidget
{
    Q_OBJECT
public:
    explicit AkkoDeviceBase(QWidget *parent = nullptr);
    static QString getDisplayName(quint32 driverId, quint16 & deviceType, int brand=0);
    static quint32 getExtrasDevice(quint32 VID, quint32 PID, quint64 MOD,QString & deviceName, quint16 & deviceType, quint16&deviceUSB);
    static bool isSupportInsideDriver(quint32 deviceId);

protected:
    void changeEvent(QEvent *event) override;

};

#endif // AKKODEVICEBASE_H
