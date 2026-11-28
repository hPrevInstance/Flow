#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QTime>
#include <QDateTime>
#include <windows.h>

QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void startFocusMode();
    void activateFocusMode();
    void endFocusMode();
    void updateEnableBtn();

private:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void onCloseClicked();
    void installHooks();
    void uninstallHooks();
    QString relativeDateText(const QDate &target, const QDate &today) const;

    Ui::MainWindow *ui;
    HHOOK hKeyboardHook = nullptr;
    // HHOOK hMouseHook = nullptr;
    bool hooksInstalled = false;
    QPoint m_dragOffset;
    QTimer *startTimer, *endTimer, *step;
    QTime remainder;
    QDateTime m_endDateTime;

    bool m_dragging = false;
};
#endif // MAINWINDOW_H
