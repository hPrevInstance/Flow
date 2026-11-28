#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QMouseEvent>
#include <windows.h>
#include "hooks.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setAttribute(Qt::WA_TranslucentBackground);

    ui->centralwidget->setAttribute(Qt::WA_StyledBackground, true);

    ui->startTimeEdit->setDisplayFormat(QStringLiteral("HH:mm:ss"));
    ui->endTimeEdit->setDisplayFormat(QStringLiteral("HH:mm:ss"));
    ui->startTimeEdit->setTime(QTime::currentTime().addSecs(300));
    ui->endTimeEdit->setTime(QTime::currentTime().addSecs(7500));

    ui->startTimeEdit->setFocusPolicy(Qt::ClickFocus);
    ui->endTimeEdit->setFocusPolicy(Qt::ClickFocus);

    startTimer = new QTimer(this);
    endTimer = new QTimer(this);
    step = new QTimer(this);

    startTimer->setSingleShot(true);
    endTimer->setSingleShot(true);

    connect(ui->closeBtn, &QToolButton::clicked, this, &MainWindow::onCloseClicked);
    connect(ui->enableBtn, &QPushButton::clicked, this, &MainWindow::startFocusMode);
    connect(startTimer, &QTimer::timeout, this, &MainWindow::activateFocusMode);
    connect(endTimer, &QTimer::timeout, this, &MainWindow::endFocusMode);
    connect(step, &QTimer::timeout, this, &MainWindow::updateEnableBtn);

    installHooks();
}

MainWindow::~MainWindow()
{
    uninstallHooks();
    delete ui;
}

void MainWindow::onCloseClicked()
{
    close();
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        m_dragOffset = event->globalPosition().toPoint() - frameGeometry().topLeft();
#else
        m_dragOffset = event->globalPos() - frameGeometry().topLeft();
#endif
        m_dragging = true;
        event->accept();
        return;
    }
    QMainWindow::mousePressEvent(event);
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && (event->buttons() & Qt::LeftButton))
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        move(event->globalPosition().toPoint() - m_dragOffset);
#else
        move(event->globalPos() - m_dragOffset);
#endif
        event->accept();
        return;
    }
    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    m_dragging = false;
    QMainWindow::mouseReleaseEvent(event);
}

void MainWindow::installHooks()
{
    if (!hooksInstalled)
    {
        hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKeyboardProc, nullptr, 0);
        // hMouseHook = SetWindowsHookEx(WH_MOUSE_LL, LowLevelMouseProc, nullptr, 0);

        if (hKeyboardHook /*&& hMouseHook*/)
        {
            hooksInstalled = true;
        }
        else
        {

            uninstallHooks();
        }
    }
}

void MainWindow::uninstallHooks()
{
    if (hKeyboardHook)
    {
        UnhookWindowsHookEx(hKeyboardHook);
        hKeyboardHook = nullptr;
    }
    /*
    if (hMouseHook)
    {
        UnhookWindowsHookEx(hMouseHook);
        hMouseHook = NULL;
    }
    */

    hooksInstalled = false;
    g_blockInput.store(false, std::memory_order_relaxed);
}

void MainWindow::startFocusMode()
{
    if (!hooksInstalled)
    {
        return;
    }

    const QTime startTime = ui->startTimeEdit->time();
    const QTime endTime = ui->endTimeEdit->time();
    const QDateTime now = QDateTime::currentDateTime();

    const QTime nowTime = QTime(now.time().hour(), now.time().minute(), now.time().second());

    QDate startDate = now.date();
    if (startTime < nowTime)
    {
        startDate = startDate.addDays(1);
    }

    const QDateTime startDateTime(startDate, startTime);

    QDate endDate = startDate;
    if (endTime < startTime)
    {
        endDate = endDate.addDays(1);
    }

    m_endDateTime = QDateTime(endDate, endTime);

    ui->closeBtn->setEnabled(false);
    ui->enableBtn->setEnabled(false);
    ui->endTimeEdit->setEnabled(false);
    ui->startTimeEdit->setEnabled(false);

    qint64 msToStart = now.msecsTo(startDateTime);
    remainder = QTime(0, 0, 0).addMSecs(static_cast<int>(msToStart));

    step->start(1000);
    g_blockInput.store(true, std::memory_order_relaxed);
    updateEnableBtn();

    if (startDateTime > now)
    {
        const qint64 msToStart = now.msecsTo(startDateTime);
        startTimer->start(static_cast<int>(msToStart));

        ui->title->setText("心流模式已部署");
        ui->title_English->setText(
            "将在" + relativeDateText(startDateTime.date(), now.date()) + startTime.toString("HH:mm:ss") + "开始控制");
        return;
    }

    activateFocusMode();
}

void MainWindow::activateFocusMode()
{
    if (!hooksInstalled)
    {
        return;
    }

    startTimer->stop();

    const QDateTime now = QDateTime::currentDateTime();
    qint64 msToEnd = now.msecsTo(m_endDateTime);

    if (msToEnd <= 0)
    {
        endFocusMode();
        return;
    }

    remainder = QTime(0, 0, 0).addMSecs(static_cast<int>(msToEnd));
    endTimer->start(static_cast<int>(msToEnd));

    ui->title->setText("心流模式已启动");
    ui->title_English->setText(
        "将在" + relativeDateText(m_endDateTime.date(), now.date()) + m_endDateTime.time().toString("HH:mm:ss") + "结束控制");
}

void MainWindow::endFocusMode()
{
    startTimer->stop();
    endTimer->stop();
    step->stop();

    g_blockInput.store(false, std::memory_order_relaxed);

    ui->closeBtn->setEnabled(true);
    ui->enableBtn->setEnabled(true);
    ui->enableBtn->setText("激活");
    ui->endTimeEdit->setEnabled(true);
    ui->startTimeEdit->setEnabled(true);

    ui->title->setText("心流");
    ui->title_English->setText("ENTER YOUR FLOW STATE");
}

QString MainWindow::relativeDateText(const QDate &target, const QDate &today) const
{
    const qint64 days = today.daysTo(target);

    if (days <= 0)
    {
        return QString();
    }
    if (days == 1)
    {
        return QStringLiteral("明天");
    }
    if (days == 2)
    {
        return QStringLiteral("后天");
    }
    return target.toString(QStringLiteral("M月d日"));
}

void MainWindow::updateEnableBtn()
{
    if (g_blockInput.load(std::memory_order_relaxed))
    {
        ui->enableBtn->setText(remainder.toString());
        if (remainder > QTime(0, 0, 0))
        {
            remainder = remainder.addSecs(-1);
        }
    }
    else
    {
        ui->enableBtn->setText("激活");
    }
}