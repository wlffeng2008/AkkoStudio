#include "ModuleGeneralMasker.h"


#include <QVBoxLayout>
#include <QApplication>
#include <QStyleOption>
#include <QScreen>
#include <QPainter>
#include <QTimer>

ModuleGeneralMasker::ModuleGeneralMasker(QWidget *cotnent, QWidget *parent)
    : QDialog(nullptr)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::MSWindowsFixedSizeDialogHint|Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);

    setStyleSheet("QDialog { background-color: rgba(240, 240, 240, 0.8);  border: none; border-radius: 20px;}");

    mainLayout = new QVBoxLayout(this);

    setFocusPolicy(Qt::StrongFocus);

    setContent(cotnent,parent);
}

void ModuleGeneralMasker::setContent(QWidget *cotnent, QWidget *pDest)
{
    if(!cotnent) return;

    cotnent->setWindowFlags(Qt::SubWindow | Qt::FramelessWindowHint | Qt::MSWindowsFixedSizeDialogHint);
    cotnent->setParent(this);
    mainLayout->addWidget(cotnent, 0, Qt::AlignCenter);

    cotnent->show();
    cotnent->installEventFilter(this);
    m_watch = cotnent;

    QRect geoMetry = QApplication::primaryScreen()->geometry();
    if(pDest)
    {
        geoMetry = pDest->frameGeometry();
        QPoint globalPos = pDest->mapToGlobal(QPoint(0,0));
        geoMetry = QRect(globalPos.x(),globalPos.y(),geoMetry.width(),geoMetry.height()).adjusted(1,1,-1,-1);
    }
    setGeometry(geoMetry);
    setFixedSize(geoMetry.size());
}

bool ModuleGeneralMasker::eventFilter(QObject*watched,QEvent*event)
{
    if (event->type() == QEvent::Hide && watched == m_watch)
    {
        layout()->removeWidget(m_watch);
        m_watch->hide();
        m_watch->setParent(nullptr);
        m_watch->removeEventFilter(this);
        if(m_nFlag == 0) QDialog::reject();
        if(m_nFlag == 1) QDialog::accept();
    }

    return QDialog::eventFilter(watched,event);
}

void ModuleGeneralMasker::paintEvent(QPaintEvent *event)
{
    QStyleOption opt;
    opt.initFrom(this);
    QPainter painter(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &painter, this);

    QDialog::paintEvent(event);
}

void ModuleGeneralMasker::showEvent(QShowEvent *event)
{
    QTimer::singleShot(100,this,[=]{
        raise();
        setFocus();
        activateWindow();
    });

    QDialog::showEvent(event);
}

void ModuleGeneralMasker::mousePressEvent(QMouseEvent *event)
{
    emit onClicked();

    QDialog::mousePressEvent(event);
}

int ModuleGeneralMasker::exec()
{
    QTimer::singleShot(100,this,[=]{
        raise();
        setFocus();
        activateWindow();
    });

    return QDialog::exec();
}